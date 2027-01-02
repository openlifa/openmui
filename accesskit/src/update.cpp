// The values of openmui.spec:accesskit as AccessKit's own structures.
module openmui.accesskit;

import std;
import openmui.spec;
import mcpplibs.mwrap.accesskit;

namespace omui::accesskit {
namespace {

struct RoleName {
    std::string_view name;
    accesskit_role   role;
};

// The names roles.json's `accesskit` column uses, as AccessKit's roles.
constexpr RoleName role_names[] = {
    {"TextRun", ACCESSKIT_ROLE_TEXT_RUN},
    {"Navigation", ACCESSKIT_ROLE_NAVIGATION},
    {"Main", ACCESSKIT_ROLE_MAIN},
    {"AlertDialog", ACCESSKIT_ROLE_ALERT_DIALOG},
    {"Application", ACCESSKIT_ROLE_APPLICATION},
    {"Article", ACCESSKIT_ROLE_ARTICLE},
    {"Blockquote", ACCESSKIT_ROLE_BLOCKQUOTE},
    {"Button", ACCESSKIT_ROLE_BUTTON},
    {"Canvas", ACCESSKIT_ROLE_CANVAS},
    {"Cell", ACCESSKIT_ROLE_CELL},
    {"CheckBox", ACCESSKIT_ROLE_CHECK_BOX},
    {"Code", ACCESSKIT_ROLE_CODE},
    {"ColumnHeader", ACCESSKIT_ROLE_COLUMN_HEADER},
    {"ComboBox", ACCESSKIT_ROLE_COMBO_BOX},
    {"Dialog", ACCESSKIT_ROLE_DIALOG},
    {"Document", ACCESSKIT_ROLE_DOCUMENT},
    {"Figure", ACCESSKIT_ROLE_FIGURE},
    {"GenericContainer", ACCESSKIT_ROLE_GENERIC_CONTAINER},
    {"Grid", ACCESSKIT_ROLE_GRID},
    {"Group", ACCESSKIT_ROLE_GROUP},
    {"Heading", ACCESSKIT_ROLE_HEADING},
    {"Image", ACCESSKIT_ROLE_IMAGE},
    {"Label", ACCESSKIT_ROLE_LABEL},
    {"Link", ACCESSKIT_ROLE_LINK},
    {"List", ACCESSKIT_ROLE_LIST},
    {"ListBox", ACCESSKIT_ROLE_LIST_BOX},
    {"ListBoxOption", ACCESSKIT_ROLE_LIST_BOX_OPTION},
    {"ListItem", ACCESSKIT_ROLE_LIST_ITEM},
    {"Log", ACCESSKIT_ROLE_LOG},
    {"Menu", ACCESSKIT_ROLE_MENU},
    {"MenuBar", ACCESSKIT_ROLE_MENU_BAR},
    {"MenuItem", ACCESSKIT_ROLE_MENU_ITEM},
    {"MenuItemCheckBox", ACCESSKIT_ROLE_MENU_ITEM_CHECK_BOX},
    {"MenuItemRadio", ACCESSKIT_ROLE_MENU_ITEM_RADIO},
    {"Meter", ACCESSKIT_ROLE_METER},
    {"Paragraph", ACCESSKIT_ROLE_PARAGRAPH},
    {"ProgressIndicator", ACCESSKIT_ROLE_PROGRESS_INDICATOR},
    {"RadioButton", ACCESSKIT_ROLE_RADIO_BUTTON},
    {"RadioGroup", ACCESSKIT_ROLE_RADIO_GROUP},
    {"Region", ACCESSKIT_ROLE_REGION},
    {"Row", ACCESSKIT_ROLE_ROW},
    {"RowHeader", ACCESSKIT_ROLE_ROW_HEADER},
    {"ScrollBar", ACCESSKIT_ROLE_SCROLL_BAR},
    {"ScrollView", ACCESSKIT_ROLE_SCROLL_VIEW},
    {"SearchInput", ACCESSKIT_ROLE_SEARCH_INPUT},
    {"Slider", ACCESSKIT_ROLE_SLIDER},
    {"SpinButton", ACCESSKIT_ROLE_SPIN_BUTTON},
    {"Splitter", ACCESSKIT_ROLE_SPLITTER},
    {"Status", ACCESSKIT_ROLE_STATUS},
    {"Switch", ACCESSKIT_ROLE_SWITCH},
    {"Tab", ACCESSKIT_ROLE_TAB},
    {"Table", ACCESSKIT_ROLE_TABLE},
    {"TabList", ACCESSKIT_ROLE_TAB_LIST},
    {"TabPanel", ACCESSKIT_ROLE_TAB_PANEL},
    {"TextInput", ACCESSKIT_ROLE_TEXT_INPUT},
    {"Timer", ACCESSKIT_ROLE_TIMER},
    {"Toolbar", ACCESSKIT_ROLE_TOOLBAR},
    {"Tooltip", ACCESSKIT_ROLE_TOOLTIP},
    {"Tree", ACCESSKIT_ROLE_TREE},
    {"TreeItem", ACCESSKIT_ROLE_TREE_ITEM},
    {"Video", ACCESSKIT_ROLE_VIDEO},
    {"Window", ACCESSKIT_ROLE_WINDOW},
};

constexpr std::optional<accesskit_role> role_of(std::string_view name) {
    for (const RoleName& r : role_names)
        if (r.name == name) return r.role;
    return std::nullopt;
}

// Every role of the spec is one of AccessKit's.
consteval bool every_role_maps() {
    for (const spec::RoleInfo& r : spec::roles)
        if (!role_of(r.accesskit)) return false;
    return role_of("Window").has_value();
}
static_assert(every_role_maps(), "a role in roles.json names no AccessKit role");

// Action is AccessKit's order.
static_assert(static_cast<int>(Action::click) == ACCESSKIT_ACTION_CLICK && static_cast<int>(Action::focus) == ACCESSKIT_ACTION_FOCUS &&
              static_cast<int>(Action::custom) == ACCESSKIT_ACTION_CUSTOM_ACTION &&
              static_cast<int>(Action::replace_selected_text) == ACCESSKIT_ACTION_REPLACE_SELECTED_TEXT &&
              static_cast<int>(Action::scroll_into_view) == ACCESSKIT_ACTION_SCROLL_INTO_VIEW &&
              static_cast<int>(Action::set_scroll_offset) == ACCESSKIT_ACTION_SET_SCROLL_OFFSET &&
              static_cast<int>(Action::set_value) == ACCESSKIT_ACTION_SET_VALUE &&
              static_cast<int>(Action::show_context_menu) == ACCESSKIT_ACTION_SHOW_CONTEXT_MENU &&
              action_count == ACCESSKIT_ACTION_SHOW_CONTEXT_MENU + 1);

void set_text(accesskit_node* n, void (*set)(accesskit_node*, const char*, std::size_t), std::string_view text) {
    if (!text.empty()) set(n, text.data(), text.size());
}

// "dismiss" → "Dismiss": what a screen reader lists.
std::string spoken(std::string_view action) {
    std::string out(action);
    std::ranges::replace(out, '_', ' ');
    if (!out.empty() && out[0] >= 'a' && out[0] <= 'z') out[0] = static_cast<char>(out[0] - 'a' + 'A');
    return out;
}

accesskit_node* make(const Node& d, float scale, bool root) {
    accesskit_node* n = accesskit_node_new(*role_of(d.role));
    set_text(n, accesskit_node_set_label_with_length, d.label);
    set_text(n, accesskit_node_set_description_with_length, d.description);
    set_text(n, accesskit_node_set_value_with_length, d.value);
    // A run always has its words, an empty line's too (AccessKit reads them).
    if (d.value.empty() && d.role == "TextRun") accesskit_node_set_value_with_length(n, "", 0);
    set_text(n, accesskit_node_set_url_with_length, d.url);
    if (d.number) accesskit_node_set_numeric_value(n, *d.number);
    if (d.min) accesskit_node_set_min_numeric_value(n, *d.min);
    if (d.max) accesskit_node_set_max_numeric_value(n, *d.max);
    if (d.step) accesskit_node_set_numeric_value_step(n, *d.step);
    if (d.scroll_x) {
        accesskit_node_set_scroll_x(n, *d.scroll_x);
        accesskit_node_set_scroll_x_min(n, 0);
    }
    if (d.scroll_x_max) accesskit_node_set_scroll_x_max(n, *d.scroll_x_max);
    if (d.scroll_y) {
        accesskit_node_set_scroll_y(n, *d.scroll_y);
        accesskit_node_set_scroll_y_min(n, 0);
    }
    if (d.scroll_y_max) accesskit_node_set_scroll_y_max(n, *d.scroll_y_max);
    if (d.level) accesskit_node_set_level(n, *d.level);
    if (d.rows) accesskit_node_set_row_count(n, *d.rows);
    if (d.sorted != Sorted::none)
        accesskit_node_set_sort_direction(n, d.sorted == Sorted::ascending ? ACCESSKIT_SORT_DIRECTION_ASCENDING : ACCESSKIT_SORT_DIRECTION_DESCENDING);
    if (d.selected) accesskit_node_set_selected(n, *d.selected);
    if (d.expanded) accesskit_node_set_expanded(n, *d.expanded);
    switch (d.toggled) {
        case Toggled::none: break;
        case Toggled::off: accesskit_node_set_toggled(n, ACCESSKIT_TOGGLED_FALSE); break;
        case Toggled::on: accesskit_node_set_toggled(n, ACCESSKIT_TOGGLED_TRUE); break;
        case Toggled::mixed: accesskit_node_set_toggled(n, ACCESSKIT_TOGGLED_MIXED); break;
    }
    switch (d.live) {
        case Live::off: break;
        case Live::polite: accesskit_node_set_live(n, ACCESSKIT_LIVE_POLITE); break;
        case Live::assertive: accesskit_node_set_live(n, ACCESSKIT_LIVE_ASSERTIVE); break;
    }
    if (d.disabled) accesskit_node_set_disabled(n);
    if (d.readonly) accesskit_node_set_read_only(n);
    if (d.required) accesskit_node_set_required(n);
    if (d.invalid) accesskit_node_set_invalid(n, ACCESSKIT_INVALID_TRUE);
    if (d.busy) accesskit_node_set_busy(n);
    if (d.hidden) accesskit_node_set_hidden(n);
    if (d.modal) accesskit_node_set_modal(n);
    if (d.multiselectable) accesskit_node_set_multiselectable(n);
    if (d.visited) accesskit_node_set_visited(n);
    for (std::size_t a = 0; a < action_count; ++a)
        if (a != static_cast<std::size_t>(Action::custom) && d.has(static_cast<Action>(a)))
            accesskit_node_add_action(n, static_cast<accesskit_action>(a));
    for (std::size_t i = 0; i < d.custom.size(); ++i) {
        accesskit_custom_action* c = accesskit_custom_action_new(static_cast<std::int32_t>(i));
        const std::string said = spoken(d.custom[i]);
        accesskit_custom_action_set_description_with_length(c, said.data(), said.size());
        accesskit_node_push_custom_action(n, c);
    }
    if (d.bounds)
        accesskit_node_set_bounds(n, accesskit_rect{d.bounds->x, d.bounds->y, d.bounds->x + d.bounds->width,
                                                    d.bounds->y + d.bounds->height});
    // Its place in its parent, less a scroll container's offset (its content moved back), as its transform: bounds are
    // the node's own, so a move is this node alone. Logical pixels; the root's scale makes them the window's physical.
    const double s = root ? scale : 1.0;
    if (s != 1 || d.origin || d.scrolled) {
        const double x = (d.origin ? d.origin->x : 0) - (d.scrolled ? d.scrolled->x : 0);
        const double y = (d.origin ? d.origin->y : 0) - (d.scrolled ? d.scrolled->y : 0);
        accesskit_node_set_transform(n, accesskit_affine{{s, 0, 0, s, s * x, s * y}});
    }
    if (!d.children.empty()) accesskit_node_set_children(n, d.children.size(), d.children.data());
    // A text field's selection over its runs; a run's characters.
    if (d.selection)
        accesskit_node_set_text_selection(n, accesskit_text_selection{{d.selection->anchor.run, d.selection->anchor.index},
                                                                      {d.selection->focus.run, d.selection->focus.index}});
    if (!d.lengths.empty()) {
        accesskit_node_set_character_lengths(n, d.lengths.size(), d.lengths.data());
        accesskit_node_set_character_positions(n, d.positions.size(), d.positions.data());
        accesskit_node_set_character_widths(n, d.widths.size(), d.widths.data());
        if (!d.word_starts.empty()) accesskit_node_set_word_starts(n, d.word_starts.size(), d.word_starts.data());
        accesskit_node_set_text_direction(n, d.rtl ? ACCESSKIT_TEXT_DIRECTION_RIGHT_TO_LEFT : ACCESSKIT_TEXT_DIRECTION_LEFT_TO_RIGHT);
        if (d.next_on_line) accesskit_node_set_next_on_line(n, d.next_on_line);
        if (d.previous_on_line) accesskit_node_set_previous_on_line(n, d.previous_on_line);
    }
    return n;
}

}  // namespace

accesskit_node* made(const Node& node, float scale, bool root) { return make(node, scale, root); }

Request request_of(const accesskit_action_request& asked) {
    Request r;
    r.target = asked.target_node;
    r.action = static_cast<Action>(asked.action);
    if (asked.data.has_value) {
        const accesskit_action_data& data = asked.data.value;
        switch (data.tag) {
            case ACCESSKIT_ACTION_DATA_CUSTOM_ACTION: r.custom = data.custom_action; break;
            case ACCESSKIT_ACTION_DATA_VALUE:
                if (data.value) r.text = std::string(data.value);
                break;
            case ACCESSKIT_ACTION_DATA_NUMERIC_VALUE: r.number = data.numeric_value; break;
            case ACCESSKIT_ACTION_DATA_SCROLL_UNIT: r.page = data.scroll_unit == ACCESSKIT_SCROLL_UNIT_PAGE; break;
            case ACCESSKIT_ACTION_DATA_SET_TEXT_SELECTION:
                r.selection = TextSelection{{data.set_text_selection.anchor.node, data.set_text_selection.anchor.character_index},
                                            {data.set_text_selection.focus.node, data.set_text_selection.focus.character_index}};
                break;
            case ACCESSKIT_ACTION_DATA_SET_SCROLL_OFFSET:
                r.point = Point{static_cast<float>(data.set_scroll_offset.x), static_cast<float>(data.set_scroll_offset.y)};
                break;
            default: break;
        }
    }
    return r;
}

}  // namespace omui::accesskit
