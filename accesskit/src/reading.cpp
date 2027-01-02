module openmui.accesskit;

import std;
import openmui.spec;
import nlohmann.json;
import mcpplibs.mwrap.accesskit;

namespace omui::accesskit {
namespace {

using Json = nlohmann::json;

// A line as the value type has it, read as it comes: what is beyond a limit ends the reading there, and not after all of it
// was kept in another shape first.
class Reader final : public Json::json_sax_t {
public:
    explicit Reader(const Limits& limits) : limits_(limits) {}

    [[nodiscard]] std::expected<Value, std::string> read(std::string_view text) {
        if (!Json::sax_parse(text, this)) return std::unexpected(why_.empty() ? "a line that is no record" : why_);
        return std::move(root_);
    }

    bool null() override { return put(Value()); }
    bool boolean(bool value) override { return put(Value(value)); }
    bool number_integer(number_integer_t value) override { return put(Value(std::int64_t{value})); }
    bool number_unsigned(number_unsigned_t value) override {
        constexpr auto most = static_cast<number_unsigned_t>(std::numeric_limits<std::int64_t>::max());
        return put(value > most ? Value(static_cast<double>(value)) : Value(static_cast<std::int64_t>(value)));
    }
    bool number_float(number_float_t value, const string_t&) override { return put(Value(double{value})); }
    bool string(string_t& value) override { return fits(value) && put(Value(std::move(value))); }
    bool binary(binary_t&) override { return false; }
    bool key(string_t& value) override {
        if (!fits(value)) return false;
        key_ = std::move(value);
        return true;
    }
    bool start_object(std::size_t) override { return open(Value(Value::Map{})); }
    bool start_array(std::size_t) override { return open(Value(Value::List{})); }
    bool end_object() override { return open_.pop_back(), true; }
    bool end_array() override { return open_.pop_back(), true; }
    bool parse_error(std::size_t, const std::string&, const Json::exception&) override { return false; }

private:
    bool refuse(std::string why) { return why_ = std::move(why), false; }
    bool fits(const std::string& text) {
        if (text.size() > limits_.text) return refuse(std::format("a text of more than {} bytes", limits_.text));
        kept_ += text.size();
        return true;
    }
    bool put(Value value, Value** where = nullptr) {
        if ((kept_ += sizeof(std::pair<std::string, Value>)) > limits_.kept) return refuse(std::format("a line that holds more than {} bytes", limits_.kept));
        Value* at = &root_;
        if (open_.empty()) root_ = std::move(value);
        else if (Value::List* list = open_.back()->list()) at = &list->emplace_back(std::move(value));
        else at = &open_.back()->map()->emplace_back(std::move(key_), std::move(value)).second;
        if (where) *where = at;
        return true;
    }
    // A value stays where it is while it is open: what holds it grows again only once it is closed.
    bool open(Value value) {
        if (open_.size() == limits_.depth) return refuse(std::format("a value deeper than {}", limits_.depth));
        Value* at = nullptr;
        if (!put(std::move(value), &at)) return false;
        open_.push_back(at);
        return true;
    }

    const Limits&       limits_;
    Value               root_;
    std::vector<Value*> open_;
    std::string         key_, why_;
    std::size_t         kept_ = 0;
};

// The bytes a value holds beyond itself, and a node.
std::size_t held_by(const Value& value) {
    std::size_t out = value.as_string().size();
    if (const auto* list = value.list())
        for (const Value& one : *list) out += sizeof(Value) + held_by(one);
    if (const auto* map = value.map())
        for (const auto& [key, one] : *map) out += sizeof(std::pair<std::string, Value>) + key.size() + held_by(one);
    return out;
}
std::size_t held_by(const SemanticNode& node) {
    std::size_t out = sizeof(SemanticNode) + 2 * node.id.size() + node.name.size() + node.description.size() + held_by(node.value) + held_by(node.properties);
    for (const ActionDesc& one : node.actions) {
        out += sizeof(ActionDesc) + one.name.size() + one.verb.size() + one.answer.size();
        for (const auto& [name, type] : one.args) out += sizeof(one.args[0]) + name.size() + type.size();
    }
    for (const auto& mark : node.marks) out += sizeof mark + mark.node.size();
    for (const std::string& child : node.children) out += sizeof child + child.size();
    return out;
}

const Value::List* list_at(const Value& of, std::string_view key) {
    const Value* at = of.get(key);
    return at ? at->list() : nullptr;
}

// A seconds' count longer than any screen reader stays: what has not changed until then is asked for again.
constexpr int kWait = 600;

}  // namespace

Reading::Reading(Limits limits) : limits_(limits) { waits_.push_back(line(Asked::snapshot, Value{}.set("op", "snapshot").set("children_limit", 0))); }

std::string Reading::line(Asked what, Value request) {
    asked_.emplace(++number_, what);
    return request.set("re", static_cast<std::int64_t>(number_)).json();
}

std::optional<std::string> Reading::says() {
    if (waits_.empty()) return std::nullopt;
    std::string next = std::move(waits_.front());
    waits_.pop_front();
    return next;
}

const SemanticNode* Reading::node(std::string_view id) const {
    const auto at = nodes_.find(id);
    return at == nodes_.end() ? nullptr : &at->second.node;
}

std::expected<void, std::string> Reading::put(const Value& said) {
    auto node = spec::node_from_value(said);
    if (!node) {
        // A role of a later version than this is a thing of which less is said, and not another thing.
        const Value* role = said.get("role");
        if (!role || spec::parse_role(role->as_string())) return std::unexpected("a node without an id or a role");
        Value less = said;
        less.set("role", spec::name(Role::generic));
        node = spec::node_from_value(less);
        if (!node) return std::unexpected("a node without an id");
    }
    if (node->id.empty()) return std::unexpected("a node with an empty id");
    auto [at, added] = nodes_.try_emplace(node->id);
    if (added) {
        if (nodes_.size() > limits_.nodes) return std::unexpected(std::format("more than {} nodes", limits_.nodes));
        at->second.key = ++keys_;
        ids_.emplace(at->second.key, node->id);
    }
    kept_ -= at->second.kept;
    at->second.node = std::move(*node);
    at->second.revision = revision_ + 1;  // the one its answer ends with
    kept_ += at->second.kept = held_by(at->second.node);
    if (kept_ > limits_.kept) return std::unexpected(std::format("a tree that holds more than {} bytes", limits_.kept));
    return {};
}

std::expected<void, std::string> Reading::took(Asked what, const Value& data) {
    midway_ = true;
    if (what == Asked::snapshot) {
        const auto* nodes = list_at(data, "nodes");
        if (!nodes || nodes->empty()) return std::unexpected("a snapshot without nodes");
        for (const Value& node : *nodes)
            if (auto good = put(node); !good) return good;
        return {};
    }
    for (const std::string_view key : {"added", "updated"})
        if (const auto* nodes = list_at(data, key))
            for (const Value& node : *nodes)
                if (auto good = put(node); !good) return good;
    if (const auto* gone = list_at(data, "removed"))
        for (const Value& id : *gone)
            if (const auto at = nodes_.find(id.as_string()); at != nodes_.end()) ids_.erase(at->second.key), kept_ -= at->second.kept, nodes_.erase(at);
    return {};
}

std::expected<void, std::string> Reading::hears(std::string_view text) {
    if (text.size() > limits_.message) return std::unexpected(std::format("a line of more than {} bytes", limits_.message));
    const auto record = Reader(limits_).read(text);
    if (!record) return std::unexpected(record.error());
    const auto said = [&](std::string_view key) { const Value* of = record->get(key); return of ? *of : Value(); };
    const std::string kind(said("kind").as_string());
    if (kind.empty()) return std::unexpected("a line that is no record, or a record without a kind");
    // What belongs to no request is news of the program's, which nobody here asked for.
    const Value* re = record->get("re");
    if (!re) return {};
    const auto at = re->type() == Value::Type::integer && re->as_int() > 0 ? asked_.find(static_cast<std::uint64_t>(re->as_int())) : asked_.end();
    if (at == asked_.end()) return std::unexpected("an answer to what was not asked");
    const Asked what = at->second;
    if (kind == "data" && (what == Asked::snapshot || what == Asked::changes)) {
        const Value* data = record->get("data");
        return data && data->map() ? took(what, *data) : std::unexpected(std::string("data that is not there"));
    }
    if (kind == "error" && what == Asked::wait && said("code").as_string() == spec::error_code::timeout) late_ = true;
    if (kind != "result") return {};
    const bool done = said("exitCode") == Value(0);
    asked_.erase(at);
    switch (what) {
        case Asked::act: return {};  // the tree says what came of it
        case Asked::snapshot:
        case Asked::changes:
            if (!done || (!known_ && !midway_)) return std::unexpected("the tree is not told");
            // All of it has come: it counts from here.
            if (std::exchange(midway_, false)) ++revision_;
            known_ = true;
            waits_.push_back(line(Asked::wait, Value{}.set("op", "wait").set("changed", true).set("timeout", kWait)));
            return {};
        case Asked::wait:
            if (!done && !std::exchange(late_, false)) return std::unexpected("a program that does not say when its tree changes");
            waits_.push_back(line(Asked::changes, Value{}.set("op", "changes")));
            return {};
    }
    return {};
}

// ------------------------------------------------------------ a window

View::View(Reading& reading, std::string root, std::string name) : reading_(reading), root_(std::move(root)), name_(std::move(name)) {}

void View::rename(std::string name) {
    if (name == name_) return;
    name_ = std::move(name);
    if (told_.empty()) alone_changed_ = true;
    else renamed_ = true;
}

const Node* View::node(std::uint64_t key) const {
    const auto at = told_.find(key);
    return at == told_.end() ? nullptr : &at->second;
}

// The tree beneath `root`: each node with those of its children there are, the root first. An error: it is none.
std::expected<std::vector<View::Place>, std::string> View::places(std::string_view root) const {
    std::vector<Place> out;
    const auto top = reading_.nodes_.find(root);
    if (top == reading_.nodes_.end()) return out;
    struct Open {
        const Reading::Held* held;
        std::size_t          depth;
    };
    std::vector<Open>                 open{{&top->second, 1}};
    std::unordered_set<std::uint64_t> placed{top->second.key};
    while (!open.empty()) {
        const auto [held, depth] = open.back();
        open.pop_back();
        if (depth > reading_.limits_.depth) return std::unexpected(std::format("nodes deeper than {}", reading_.limits_.depth));
        Place& here = out.emplace_back(held);
        for (const std::string& id : held->node.children) {
            const auto child = reading_.nodes_.find(id);
            if (child == reading_.nodes_.end()) continue;  // told later, or kept back
            if (!placed.insert(child->second.key).second) return std::unexpected(std::format("the node {} has two places", id.substr(0, 200)));
            here.children.push_back(child->second.key);
            open.push_back({&child->second, depth + 1});
        }
    }
    return out;
}

// The tree's own root: nobody's child. Of several it is the one it was, or the first by name.
std::string View::top() const {
    std::unordered_set<std::string_view> children;
    for (const auto& [id, held] : reading_.nodes_) children.insert(held.node.children.begin(), held.node.children.end());
    std::string_view out;
    for (const auto& [id, held] : reading_.nodes_) {
        if (children.contains(id)) continue;
        if (id == found_) return found_;
        if (out.empty() || id < out) out = id;
    }
    return std::string(out);
}

std::expected<void, std::string> View::refresh() {
    if (!refused_.empty()) return std::unexpected(refused_);
    if (!reading_.known_ || reading_.midway_ || (seen_ == reading_.revision_ && !renamed_)) return {};
    auto tree = places(root_.empty() ? found_ : root_);
    // There are nodes outside of it, or it is gone: another may be the root now.
    if (root_.empty() && (!tree || tree->size() != reading_.nodes_.size()))
        if (std::string other = top(); other != found_) found_ = std::move(other), tree = places(found_);
    if (!tree) {
        refused_ = tree.error();
        alone_changed_ = !told_.empty();
        told_.clear(), fresh_.clear(), root_key_ = focus_ = 0, focus_moved_ = false;
        return std::unexpected(refused_);
    }
    const std::uint64_t                     root = tree->empty() ? 0 : tree->front().held->key;
    std::uint64_t                           focus = root;
    std::unordered_map<std::uint64_t, Node> now;
    for (auto& [held, children] : *tree) {
        if (held->node.states.has(State::focused)) focus = held->key;
        // One that did not change is as it was told, but for which of its children there are.
        auto       before = told_.extract(held->key);
        const bool named = held->key == root || held->key == root_key_;
        if (!before.empty() && held->revision <= seen_ && !(named && (renamed_ || root != root_key_))) {
            if (before.mapped().children != children) before.mapped().children = std::move(children), fresh_.insert(held->key);
            now.insert(std::move(before));
            continue;
        }
        Node node = describe(held->node);
        node.key = held->key, node.children = std::move(children);
        if (held->key == root) {
            node.role = "Window";
            if (!name_.empty()) node.label = name_;
        }
        if (before.empty() || before.mapped() != node) fresh_.insert(held->key);
        now.emplace(held->key, std::move(node));
    }
    std::erase_if(fresh_, [&](std::uint64_t key) { return !now.contains(key); });
    focus_moved_ = focus_moved_ || focus != focus_ || root != root_key_;
    alone_changed_ = now.empty() && !told_.empty();
    told_ = std::move(now), focus_ = focus, root_key_ = root, seen_ = reading_.revision_, renamed_ = false;
    return {};
}

accesskit_tree_update* View::whole(float scale) const {
    // Nothing of it is known, or it went, or is no tree: the window, with nothing in it.
    if (told_.empty()) {
        constexpr std::uint64_t window = ~std::uint64_t{0};
        accesskit_tree_update* update = accesskit_tree_update_with_focus(window);
        Node alone;
        alone.role = "Window", alone.label = name_;
        accesskit_tree_update_push_node(update, window, made(alone, scale, true));
        accesskit_tree_update_set_tree_info(update, accesskit_tree_info_new(window));
        return update;
    }
    accesskit_tree_update* update = accesskit_tree_update_with_capacity_and_focus(told_.size(), focus_);
    for (const auto& [key, node] : told_) accesskit_tree_update_push_node(update, key, made(node, scale, key == root_key_));
    accesskit_tree_update_set_tree_info(update, accesskit_tree_info_new(root_key_));
    return update;
}

accesskit_tree_update* View::changed(float scale) {
    alone_changed_ = false;
    if (told_.empty()) return focus_moved_ = false, whole(scale);
    // A root that is another than it was is told with all that is in it.
    accesskit_tree_update* update = accesskit_tree_update_with_capacity_and_focus(fresh_.size() + 1, focus_);
    for (const std::uint64_t key : std::exchange(fresh_, {})) accesskit_tree_update_push_node(update, key, made(told_.at(key), scale, key == root_key_));
    accesskit_tree_update_set_tree_info(update, accesskit_tree_info_new(root_key_));
    focus_moved_ = false;
    return update;
}

std::expected<Act, std::string> View::asks(const Request& request, Effect most) {
    const auto id = reading_.ids_.find(request.target);
    if (id == reading_.ids_.end() || !told_.contains(request.target)) return std::unexpected("there is no such node any more");
    auto act = act_of(reading_.nodes_.at(id->second).node, request);
    if (!act) return std::unexpected("the node has nothing of this kind to do");
    if (act->person) return std::unexpected("only the person does this, by the device's own input");
    if (act->effect > most) return std::unexpected(std::format("it is {}, and a reader here does no more than what is {}", spec::name(act->effect), spec::name(most)));
    Value line = Value{}.set("op", "act").set("node", id->second).set("action", act->name);
    if (!act->args.is_null()) line.set("args", act->args);
    // The person's own hands, as a click is: what it would answer, this answers.
    if (!act->answer.empty()) line.set("answer", act->answer);
    reading_.waits_.push_back(reading_.line(Reading::Asked::act, std::move(line)));
    return std::move(*act);
}

}  // namespace omui::accesskit
