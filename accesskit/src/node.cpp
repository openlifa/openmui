module openmui.accesskit;

import std;
import openmui.spec;

namespace omui::accesskit {
namespace {

constexpr std::uint64_t fnv1a(std::string_view text) noexcept {
    std::uint64_t hash = 0xcbf29ce484222325;
    for (const char c : text) hash = (hash ^ static_cast<unsigned char>(c)) * 0x100000001b3;
    return hash;
}

// A line of scrolling, for a screen reader's scroll up / down without a page.
constexpr double line = 40;

bool toggles(Role r) noexcept {
    switch (r) {
        case Role::checkbox:
        case Role::switch_:
        case Role::toggle_button:
        case Role::radio:
        case Role::menu_item_checkbox:
        case Role::menu_item_radio: return true;
        default: return false;
    }
}

bool ranged(Role r) noexcept {
    switch (r) {
        case Role::slider:
        case Role::spin_button:
        case Role::progress:
        case Role::meter:
        case Role::timeline:
        case Role::scroll_bar:
        case Role::splitter: return true;
        default: return false;
    }
}

// Selection is a state of these, so "not selected" is said too.
bool selectable(Role r) noexcept {
    switch (r) {
        case Role::tab:
        case Role::option:
        case Role::tree_item:
        case Role::row:
        case Role::cell: return true;
        default: return false;
    }
}

std::optional<double> number_at(const Value& v, std::string_view key) {
    const Value* f = v.get(key);
    if (f && f->is_number()) return f->as_double();
    return std::nullopt;
}

std::string text_of(const Value& v) {
    switch (v.type()) {
        case Value::Type::text: return std::string(v.as_string());
        case Value::Type::integer: return std::format("{}", v.as_int());
        case Value::Type::real: return std::format("{}", v.as_double());
        case Value::Type::boolean: return v.as_bool() ? "true" : "false";
        default: return {};
    }
}

}  // namespace

std::uint64_t key_of(std::string_view id) noexcept {
    const std::uint64_t k = fnv1a(id);
    return k == 0 ? 1 : k;
}

std::string_view click_action(const SemanticNode& node) noexcept {
    for (std::string_view a : {"activate", "toggle", "select"})
        if (node.action(a)) return a;
    return {};
}

Node describe(const SemanticNode& n) {
    Node out;
    out.key = key_of(n.id);
    const auto ri = static_cast<std::size_t>(n.role);
    out.role = ri < spec::roles.size() ? spec::roles[ri].accesskit : std::string_view{"GenericContainer"};
    // AccessKit reads a label's name from its value.
    if (out.role == "Label") out.value = n.name;
    else out.label = n.name;
    out.description = n.description;

    const Value& v = n.value;
    if (n.role == Role::heading && v.is_number()) {
        out.level = static_cast<std::size_t>(std::max<std::int64_t>(1, v.as_int()));
    } else if (toggles(n.role)) {
        if (v.type() == Value::Type::boolean) out.toggled = v.as_bool() ? Toggled::on : Toggled::off;
        else if (v.as_string() == "mixed") out.toggled = Toggled::mixed;
        else out.toggled = Toggled::off;
        if (n.states.has(State::checked)) out.toggled = Toggled::on;
        if (n.states.has(State::mixed)) out.toggled = Toggled::mixed;
    } else if (n.role == Role::link) {
        if (const Value* href = n.properties.get("href")) out.url = std::string(href->as_string());
    } else if (n.role == Role::scroll_view && v.map()) {
        out.scroll_x = number_at(v, "x");
        out.scroll_y = number_at(v, "y");
        out.scroll_x_max = number_at(v, "max_x");
        out.scroll_y_max = number_at(v, "max_y");
    } else if (v.map()) {
        out.number = number_at(v, "value");
        out.min = number_at(v, "min");
        out.max = number_at(v, "max");
        out.step = number_at(v, "step");
        if (!out.number)
            if (const Value* f = v.get("value")) out.value = text_of(*f);
    } else if (v.is_number() && ranged(n.role)) {
        out.number = v.as_double();
    } else if (out.role != "Label") {
        out.value = text_of(v);
    }
    if (n.role == Role::progress && out.number && !out.max) {
        out.min = 0;
        out.max = 1;
    }

    const spec::StateSet s = n.states;
    out.disabled = s.has(State::disabled);
    out.readonly = s.has(State::readonly);
    out.required = s.has(State::required);
    out.invalid = s.has(State::invalid);
    out.busy = s.has(State::busy);
    out.hidden = s.has(State::hidden);
    out.modal = s.has(State::modal);
    out.multiselectable = s.has(State::multiselectable);
    out.visited = s.has(State::visited);
    if (s.has(State::selected)) out.selected = true;
    else if (selectable(n.role)) out.selected = false;
    if (s.has(State::expanded)) out.expanded = true;
    else if (s.has(State::collapsible) || n.action("expand")) out.expanded = false;
    if (n.role == Role::status || n.role == Role::timer) out.live = Live::polite;
    else if (n.role == Role::alert_dialog) out.live = Live::assertive;

    // Actions: AccessKit's name where it has one, else a custom action.
    const std::string_view click = click_action(n);
    if (!click.empty()) out.add(Action::click);
    if (s.has(State::focusable) || n.action("focus")) out.add(Action::focus);
    for (const ActionDesc& a : n.actions) {
        const std::string_view name = a.name;
        if (name == click || name == "focus") continue;
        if (name == "blur") out.add(Action::blur);
        else if (name == "expand") out.add(Action::expand);
        else if (name == "collapse") out.add(Action::collapse);
        else if (name == "increment") out.add(Action::increment);
        else if (name == "decrement") out.add(Action::decrement);
        else if (name == "set_value" || name == "seek") out.add(Action::set_value);
        else if (name == "replace_selection") out.add(Action::replace_selected_text);
        else if (name == "scroll_into_view") out.add(Action::scroll_into_view);
        else if (name == "scroll_to") out.add(Action::set_scroll_offset);
        else if (name == "scroll_by") {
            out.add(Action::scroll_up);
            out.add(Action::scroll_down);
            out.add(Action::scroll_left);
            out.add(Action::scroll_right);
        } else if (name == "open_menu") out.add(Action::show_context_menu);
        else if (a.args.empty()) out.custom.push_back(a.name);  // dismiss, deselect, a second of the clicks
    }
    if (!out.custom.empty()) out.add(Action::custom);

    out.bounds = n.bounds;
    out.children.reserve(n.children.size());
    for (const std::string& c : n.children) out.children.push_back(key_of(c));
    return out;
}

std::optional<Act> act_of(const SemanticNode& node, const Request& request) {
    std::string_view action;
    Value       args;
    switch (request.action) {
        case Action::click: action = click_action(node); break;
        case Action::focus: action = "focus"; break;
        case Action::blur: action = "blur"; break;
        case Action::expand: action = "expand"; break;
        case Action::collapse: action = "collapse"; break;
        case Action::increment: action = "increment"; break;
        case Action::decrement: action = "decrement"; break;
        case Action::scroll_into_view: action = "scroll_into_view"; break;
        case Action::show_context_menu: action = "open_menu"; break;
        case Action::custom: {
            const Node told = describe(node);
            if (request.custom >= 0 && static_cast<std::size_t>(request.custom) < told.custom.size())
                if (const ActionDesc* its = node.action(told.custom[static_cast<std::size_t>(request.custom)])) action = its->name;
            break;
        }
        case Action::set_value:
            if (node.action("set_value")) {
                action = "set_value";
                args = Value{}.set("value", request.number ? Value(*request.number) : Value(request.text.value_or(std::string{})));
            } else if (node.action("seek") && request.number) {
                action = "seek";
                args = Value{}.set("time", *request.number);
            }
            break;
        case Action::replace_selected_text:
            action = "replace_selection";
            args = Value{}.set("text", request.text.value_or(std::string{}));
            break;
        case Action::set_scroll_offset:
        case Action::scroll_to_point:
            if (request.point) {
                action = "scroll_to";
                args = Value{}.set("x", static_cast<double>(request.point->x)).set("y", static_cast<double>(request.point->y));
            }
            break;
        case Action::scroll_up:
        case Action::scroll_down:
        case Action::scroll_left:
        case Action::scroll_right: {
            action = "scroll_by";
            const bool back = request.action == Action::scroll_up || request.action == Action::scroll_left;
            const Value by = request.page ? Value(back ? "-page" : "page") : Value(back ? -line : line);
            const bool vertical = request.action == Action::scroll_up || request.action == Action::scroll_down;
            args = Value{}.set("dx", vertical ? Value(0.0) : by).set("dy", vertical ? by : Value(0.0));
            break;
        }
        default: break;
    }
    const ActionDesc* offered = action.empty() ? nullptr : node.action(action);
    if (!offered) return std::nullopt;
    return Act{offered->name, std::move(args), offered->effect, offered->answer, offered->person};
}

}  // namespace omui::accesskit
