module openmui.spec;

import std;

namespace omui::accesskit {
namespace {

constexpr std::uint64_t fnv1a(std::string_view text) noexcept {
    std::uint64_t hash = 0xcbf29ce484222325;
    for (const char c : text) hash = (hash ^ static_cast<unsigned char>(c)) * 0x100000001b3;
    return hash;
}

// A line of scrolling, for a screen reader's scroll up / down without a page.
constexpr double line = 40;

// ---- the registry's words for states and properties, and what each is of a node here

struct Word {
    std::string_view word;
    void (*say)(Node&, const Value&);
};
constexpr Word said[] = {
    {"label", [](Node& out, const Value& value) { (out.role == "Label" ? out.value : out.label) = value.as_string(); }},  // AccessKit reads a label's name from its value
    {"description", [](Node& out, const Value& value) { out.description = value.as_string(); }},
    {"value", [](Node& out, const Value& value) { if (out.role != "Label") out.value = value.as_string(); }},
    {"url", [](Node& out, const Value& value) { out.url = value.as_string(); }},
    {"numeric_value", [](Node& out, const Value& value) { out.number = value.as_double(); }},
    {"min_numeric_value", [](Node& out, const Value& value) { out.min = value.as_double(); }},
    {"max_numeric_value", [](Node& out, const Value& value) { out.max = value.as_double(); }},
    {"numeric_value_step", [](Node& out, const Value& value) { out.step = value.as_double(); }},
    {"scroll_x", [](Node& out, const Value& value) { out.scroll_x = value.as_double(); }},
    {"scroll_y", [](Node& out, const Value& value) { out.scroll_y = value.as_double(); }},
    {"scroll_x_max", [](Node& out, const Value& value) { out.scroll_x_max = value.as_double(); }},
    {"scroll_y_max", [](Node& out, const Value& value) { out.scroll_y_max = value.as_double(); }},
    {"level", [](Node& out, const Value& value) { out.level = static_cast<std::size_t>(std::max<std::int64_t>(1, value.as_int())); }},
    {"row_count", [](Node& out, const Value& value) { out.rows = static_cast<std::size_t>(std::max<std::int64_t>(0, value.as_int())); }},
    {"sort_direction", [](Node& out, const Value& value) { out.sorted = value.as_string() == "ascending" ? Sorted::ascending : value.as_string() == "descending" ? Sorted::descending : Sorted::none; }},
    {"toggled", [](Node& out, const Value& value) { out.toggled = value.as_string() == "mixed" ? Toggled::mixed : value.as_bool() ? Toggled::on : Toggled::off; }},
    {"selected", [](Node& out, const Value& value) { out.selected = value.as_bool(); }},
    {"expanded", [](Node& out, const Value& value) { out.expanded = value.as_bool(); }},
    {"disabled", [](Node& out, const Value&) { out.disabled = true; }},
    {"busy", [](Node& out, const Value&) { out.busy = true; }},
    {"hidden", [](Node& out, const Value&) { out.hidden = true; }},
    {"invalid", [](Node& out, const Value&) { out.invalid = true; }},
    {"required", [](Node& out, const Value&) { out.required = true; }},
    {"read_only", [](Node& out, const Value&) { out.readonly = true; }},
    {"multiselectable", [](Node& out, const Value&) { out.multiselectable = true; }},
    {"modal", [](Node& out, const Value&) { out.modal = true; }},
    {"visited", [](Node& out, const Value&) { out.visited = true; }},
    {"Focus", [](Node& out, const Value&) { out.add(Action::focus); }},
};

constexpr const Word* word_of(std::string_view word) noexcept {
    for (const Word& one : said)
        if (one.word == word) return &one;
    return nullptr;
}
consteval bool every_word_is_one() {
    for (const spec::StateInfo& one : spec::states)
        if (one.accesskit != "-" && !word_of(one.accesskit)) return false;
    for (const spec::NodePropertyInfo& one : spec::node_properties)
        if (one.accesskit != "-" && !word_of(one.accesskit)) return false;
    return true;
}
static_assert(every_word_is_one(), "a word for AccessKit in states.json or properties.json is none here");

// ---- its words for actions

// The actions a word of the registry names: one, or several apart by spaces (a scroll is asked for by its direction).
constexpr std::uint32_t none_such = 1u << 31;
constexpr std::uint32_t asked_by(std::string_view word) noexcept {
    std::uint32_t bits = 0;
    if (word == "-") return bits;
    while (!word.empty()) {
        const std::size_t end = std::min(word.find(' '), word.size());
        std::uint32_t bit = none_such;
        for (std::size_t index = 0; index < action_count; ++index)
            if (action_names[index] == word.substr(0, end)) bit = 1u << index;
        bits |= bit;
        word.remove_prefix(std::min(end + 1, word.size()));
    }
    return bits;
}
constexpr bool asks(std::string_view word, Action action) noexcept { return asked_by(word) >> static_cast<unsigned>(action) & 1u; }

consteval bool every_action_is_one() {
    for (const spec::ActionInfo& one : spec::actions)
        if (asked_by(one.accesskit) & none_such) return false;
    return true;
}
static_assert(every_action_is_one(), "a word for AccessKit in actions.json is no action of its");

}  // namespace

std::uint64_t key_of(std::string_view id) noexcept {
    const std::uint64_t k = fnv1a(id);
    return k == 0 ? 1 : k;
}

std::int32_t custom_number(std::string_view name) noexcept {
    const std::uint64_t hash = fnv1a(name);
    return static_cast<std::int32_t>((hash ^ hash >> 32) & 0x7fffffff);
}

std::string_view action_for(const SemanticNode& node, Action asked) noexcept {
    for (const spec::ActionInfo& one : spec::actions)
        if (asked != Action::custom && asks(one.accesskit, asked) && node.action(one.name)) return one.name;
    return {};
}

Node describe(const SemanticNode& node) {
    Node out;
    out.key = key_of(node.id);
    const auto role = static_cast<std::size_t>(node.role);
    if (role < spec::roles.size()) {
        out.role = spec::roles[role].accesskit;
        out.live = spec::roles[role].live == "assertive" ? Live::assertive : spec::roles[role].live == "polite" ? Live::polite : Live::off;
    }
    for (const spec::Fact& fact : spec::told(node))
        if (const Word* word = word_of(fact.accesskit)) word->say(out, fact.value);

    // What it can be asked. What has no word of its own, and what another has taken (a second of the clicks), is asked for by
    // its name, where a name is enough: it takes no arguments.
    for (const ActionDesc& offered : node.actions) {
        const auto listed = spec::parse_action(offered.name);
        const std::uint32_t bits = listed ? asked_by(spec::actions[static_cast<std::size_t>(*listed)].accesskit) : 0;
        bool taken = false;
        for (std::size_t index = 0; index < action_count; ++index) {
            const auto action = static_cast<Action>(index);
            if ((bits >> index & 1u) == 0 || action == Action::custom || action_for(node, action) != offered.name) continue;
            taken = true;
            // A selection is of a text's runs, which a node alone does not have: who lays the text out adds it.
            if (action != Action::set_text_selection) out.add(action);
        }
        if (!taken && offered.args.empty()) out.custom.push_back(offered.name);
    }
    if (!out.custom.empty()) out.add(Action::custom);

    out.bounds = node.bounds;
    out.children.reserve(node.children.size());
    for (const std::string& child : node.children) out.children.push_back(key_of(child));
    return out;
}

std::optional<Act> act_of(const SemanticNode& node, const Request& request) {
    std::string name(action_for(node, request.action));
    if (request.action == Action::custom) {
        const Node told = describe(node);
        const auto chosen = std::ranges::find(told.custom, request.custom, custom_number);
        if (chosen != told.custom.end()) name = *chosen;
    }
    if (request.action == Action::scroll_to_point) name = "scroll_to";  // the same place, asked for otherwise
    const ActionDesc* offered = name.empty() ? nullptr : node.action(name);
    if (!offered) return std::nullopt;

    Value args;
    switch (request.action) {
        case Action::set_value:
            if (name == "seek") {
                if (!request.number) return std::nullopt;
                args.set("time", *request.number);
            } else {
                args.set("value", request.number ? Value(*request.number) : Value(request.text.value_or(std::string{})));
            }
            break;
        case Action::replace_selected_text: args.set("text", request.text.value_or(std::string{})); break;
        case Action::set_scroll_offset:
        case Action::scroll_to_point:
            if (!request.point) return std::nullopt;
            args.set("x", static_cast<double>(request.point->x)).set("y", static_cast<double>(request.point->y));
            break;
        case Action::scroll_up:
        case Action::scroll_down:
        case Action::scroll_left:
        case Action::scroll_right: {
            const bool back = request.action == Action::scroll_up || request.action == Action::scroll_left;
            const Value by = request.page ? Value(back ? "-page" : "page") : Value(back ? -line : line);
            const bool vertical = request.action == Action::scroll_up || request.action == Action::scroll_down;
            args.set("dx", vertical ? Value(0.0) : by).set("dy", vertical ? by : Value(0.0));
            break;
        }
        case Action::set_text_selection: return std::nullopt;  // in a text's runs: the host's to understand
        default: break;
    }
    return Act{offered->name, std::move(args), offered->effect, offered->answer, offered->person};
}

}  // namespace omui::accesskit
