module openmui.spec;

import std;

namespace omui::spec {
namespace {

// A role out of the registry's range is a role that means nothing of its own.
const RoleInfo& info_of(Role role) noexcept {
    const auto index = static_cast<std::size_t>(role);
    return roles[index < roles.size() ? index : static_cast<std::size_t>(Role::generic)];
}

const StateInfo& info_of(State state) noexcept { return states[static_cast<std::size_t>(state)]; }
const NodePropertyInfo& info_of(NodeProperty property) noexcept { return node_properties[static_cast<std::size_t>(property)]; }

// What no reader has a word for is not told.
bool silent(std::string_view aria, std::string_view accesskit) noexcept { return aria == "-" && accesskit == "-"; }

}  // namespace

std::string words(const Value& value) {
    switch (value.type()) {
        case Value::Type::text: return std::string(value.as_string());
        case Value::Type::integer: return std::format("{}", value.as_int());
        case Value::Type::real: return std::format("{}", value.as_double());
        default: return {};
    }
}

std::vector<Fact> told(const SemanticNode& node) {
    std::vector<Fact> out;
    const RoleInfo& role = info_of(node.role);
    const auto say = [&](const auto& info, Value value) {
        if (!silent(info.aria, info.accesskit)) out.push_back({info.name, info.aria, info.accesskit, std::move(value)});
    };
    if (!node.name.empty()) out.push_back({"name", "aria-label", "label", node.name});
    if (!node.description.empty()) out.push_back({"description", "aria-description", "description", node.description});

    const bool counted = role.number && node.value.is_number();
    if (counted) out.push_back({"value", "aria-valuenow", "numeric_value", node.value});
    else if (std::string shown = words(node.value); !shown.empty()) out.push_back({"value", "-", "value", std::move(shown)});

    for (std::size_t index = 0; index < states.size(); ++index) {
        const auto state = static_cast<State>(index);
        const bool stated = node.states.has(state);
        switch (state) {
            case State::checked:
                if (node.states.has(State::mixed)) say(info_of(state), "mixed");
                else if (stated || role.tells == info_of(state).name) say(info_of(state), stated);
                break;
            case State::selected:
                if (stated || role.tells == info_of(state).name || node.action("select")) say(info_of(state), stated);
                break;
            case State::expanded:
                if (stated || node.states.has(State::collapsible) || node.action("expand")) say(info_of(state), stated);
                break;
            case State::mixed:
            case State::collapsible: break;  // said by `checked` and `expanded`
            default:
                if (stated) say(info_of(state), true);
        }
    }

    for (std::size_t index = 0; index < node_properties.size(); ++index) {
        const auto property = static_cast<NodeProperty>(index);
        const NodePropertyInfo& info = info_of(property);
        if (const Value* stated = node.properties.get(info.name)) {
            if (!stated->is_null()) say(info, *stated);
        } else if (counted && (node.role == Role::progress || node.role == Role::meter)) {
            if (property == NodeProperty::min) say(info, 0);
            if (property == NodeProperty::max) say(info, 1);
        }
    }
    return out;
}

std::vector<std::pair<std::string, std::string>> aria_attributes(const SemanticNode& node) {
    std::vector<std::pair<std::string, std::string>> out;
    const std::string_view role = info_of(node.role).aria;
    // `application` turns a screen reader's own reading off for all that is inside: a page's root is its elements.
    const bool root = role == "application";
    if (!root && role != "generic") out.emplace_back("role", role);
    // ARIA gives these no name: theirs is the text they hold.
    const bool nameless = root || role == "none" || role == "generic" || role == "paragraph" || role == "code";
    for (const Fact& fact : told(node)) {
        std::string_view word = fact.aria;
        if (word == "tabindex") {
            out.emplace_back(word, "-1");
            continue;
        }
        if (!word.starts_with("aria-")) continue;
        if (word == "aria-label" && nameless) continue;
        if (word == "aria-checked" && role == "button") word = "aria-pressed";
        // ARIA counts the rows of a table alone.
        if (word == "aria-rowcount" && role != "table" && role != "grid") continue;
        const bool flag = fact.value.type() == Value::Type::boolean;
        out.emplace_back(word, flag ? (fact.value.as_bool() ? "true" : "false") : words(fact.value));
    }
    std::ranges::sort(out);
    return out;
}

}  // namespace omui::spec
