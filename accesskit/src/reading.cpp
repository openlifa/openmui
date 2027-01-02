module openmui.accesskit;

import std;
import openmui.spec;
import nlohmann.json;
import mcpplibs.mwrap.accesskit;

namespace omui::accesskit {
namespace {

using Json = nlohmann::json;

// As the value type has it; none where it is deeper than `depth`, or has a longer text.
std::optional<Value> value_of(const Json& from, const Limits& limits, std::size_t depth) {
    if (depth == 0) return std::nullopt;
    if (from.is_boolean()) return Value(from.get<bool>());
    if (from.is_number_integer()) return Value(from.get<std::int64_t>());
    if (from.is_number()) return Value(from.get<double>());
    if (from.is_string()) {
        const auto& text = from.get_ref<const std::string&>();
        if (text.size() > limits.text) return std::nullopt;
        return Value(text);
    }
    if (from.is_array()) {
        Value::List list;
        list.reserve(from.size());
        for (const Json& one : from) {
            auto value = value_of(one, limits, depth - 1);
            if (!value) return std::nullopt;
            list.push_back(std::move(*value));
        }
        return Value(std::move(list));
    }
    if (from.is_object()) {
        Value::Map map;
        map.reserve(from.size());
        for (auto one = from.begin(); one != from.end(); ++one) {
            auto value = value_of(one.value(), limits, depth - 1);
            if (!value || one.key().size() > limits.text) return std::nullopt;
            map.emplace_back(one.key(), std::move(*value));
        }
        return Value(std::move(map));
    }
    return Value();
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
    at->second.node = std::move(*node);
    at->second.revision = revision_;
    return {};
}

std::expected<void, std::string> Reading::took(Asked what, const Value& data) {
    ++revision_;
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
            if (const auto at = nodes_.find(id.as_string()); at != nodes_.end()) ids_.erase(at->second.key), nodes_.erase(at);
    return {};
}

std::expected<void, std::string> Reading::hears(std::string_view text) {
    if (text.size() > limits_.message) return std::unexpected(std::format("a line of more than {} bytes", limits_.message));
    const Json root = Json::parse(text, nullptr, false);
    if (!root.is_object()) return std::unexpected("a line that is no record");
    const auto re = root.find("re"), kind = root.find("kind");
    if (kind == root.end() || !kind->is_string()) return std::unexpected("a record without a kind");
    // What belongs to no request is news of the program's, which nobody here asked for.
    if (re == root.end()) return {};
    const auto at = re->is_number_unsigned() ? asked_.find(re->get<std::uint64_t>()) : asked_.end();
    if (at == asked_.end()) return std::unexpected("an answer to what was not asked");
    const Asked what = at->second;
    if (*kind == "data" && (what == Asked::snapshot || what == Asked::changes)) {
        const auto said = root.find("data");
        const auto data = said == root.end() ? std::nullopt : value_of(*said, limits_, limits_.depth);
        if (!data) return std::unexpected(std::format("data that is not there, deeper than {} or with a text of more than {} bytes", limits_.depth, limits_.text));
        return took(what, *data);
    }
    if (*kind == "error" && what == Asked::wait)
        if (const auto why = root.find("code"); why != root.end() && why->is_string() && why->get_ref<const std::string&>() == spec::error_code::timeout) late_ = true;
    if (*kind != "result") return {};
    const auto code = root.find("exitCode");
    const bool done = code != root.end() && code->is_number_integer() && code->get<std::int64_t>() == 0;
    asked_.erase(at);
    switch (what) {
        case Asked::act: return {};  // the tree says what came of it
        case Asked::snapshot:
        case Asked::changes:
            if (!done || revision_ == 0) return std::unexpected("the tree is not told");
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
    renamed_ = renamed_ || name != name_;
    name_ = std::move(name);
}

const Node* View::node(std::uint64_t key) const {
    const auto at = told_.find(key);
    return at == told_.end() ? nullptr : &at->second;
}

std::expected<void, std::string> View::refresh() {
    if (!reading_.known() || (seen_ == reading_.revision() && !renamed_)) return {};
    if (root_.empty())
        // The one that is nobody's child.
        for (std::set<std::string_view> children; root_.empty();) {
            for (const auto& [id, held] : reading_.nodes_) children.insert(held.node.children.begin(), held.node.children.end());
            for (const auto& [id, held] : reading_.nodes_)
                if (!children.contains(id) && (root_.empty() || id < root_)) root_ = id;
            break;
        }
    std::unordered_map<std::uint64_t, Node> now;
    std::uint64_t                           focus = 0, root = 0;
    struct Place {
        const Reading::Held* held;
        std::size_t          depth;
    };
    std::vector<Place> open;
    const auto top = reading_.nodes_.find(root_);
    if (top != reading_.nodes_.end()) open.push_back({&top->second, 1}), root = top->second.key;
    std::unordered_set<std::uint64_t> placed{root};
    while (!open.empty()) {
        const auto [held, depth] = open.back();
        open.pop_back();
        if (depth > reading_.limits_.depth) return std::unexpected(std::format("nodes deeper than {}", reading_.limits_.depth));
        std::vector<std::uint64_t> children;
        for (const std::string& id : held->node.children) {
            const auto child = reading_.nodes_.find(id);
            if (child == reading_.nodes_.end()) continue;  // told later, or kept back
            if (!placed.insert(child->second.key).second) return std::unexpected(std::format("the node {} has two places", id.substr(0, 200)));
            children.push_back(child->second.key);
            open.push_back({&child->second, depth + 1});
        }
        if (held->node.states.has(State::focused)) focus = held->key;
        // One that did not change is as it was told, but for which of its children there are.
        auto before = told_.extract(held->key);
        if (!before.empty() && held->revision <= seen_ && !(renamed_ && held->key == root)) {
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
    if (focus == 0) focus = root;
    std::erase_if(fresh_, [&](std::uint64_t key) { return !now.contains(key); });
    focus_moved_ = focus_moved_ || focus != focus_ || root != root_key_;
    told_ = std::move(now), focus_ = focus, root_key_ = root, seen_ = reading_.revision(), renamed_ = false;
    return {};
}

accesskit_tree_update* View::whole(float scale) const {
    // Nothing of it is known, or it went: the window, with nothing in it.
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
    if (told_.empty()) return whole(scale);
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
