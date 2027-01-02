// openmui.spec:accesskit — what a node is in AccessKit's model of one, and what a screen reader's request means on it (S-19,
// S-20). These are values: AccessKit itself is not needed for them, and the package `openlifa.openmui-accesskit` makes its
// structures of them.
//
// What a node tells is the specification's `told`; the words for it — roles, states, properties, actions — are the registry's
// `accesskit` columns. Here is what each of those words is of AccessKit's, and a word that is none does not compile.
//
// A node keeps its id as a 64-bit key (FNV-1a of the path), so that it is the same node from one update to the next.
export module openmui.spec:accesskit;

import std;
import :registry;
import :geometry;
import :value;
import :node;

export namespace omui::accesskit {

// The tree's own words.
using spec::ActionDesc;
using spec::Effect;
using spec::Point;
using spec::Rect;
using spec::Role;
using spec::SemanticDelta;
using spec::SemanticNode;
using spec::State;
using spec::Value;

// AccessKit's actions, in its order (native code holds the two together).
enum class Action : std::uint8_t {
    click,
    focus,
    blur,
    collapse,
    expand,
    custom,
    decrement,
    increment,
    hide_tooltip,
    show_tooltip,
    replace_selected_text,
    scroll_down,
    scroll_left,
    scroll_right,
    scroll_up,
    scroll_into_view,
    scroll_to_point,
    set_scroll_offset,
    set_text_selection,
    set_sequential_focus_navigation_starting_point,
    set_value,
    show_context_menu,
};
// Their names, as AccessKit and the registry write them.
inline constexpr std::array<std::string_view, 22> action_names{
    "Click",         "Focus",         "Blur",
    "Collapse",      "Expand",        "CustomAction",
    "Decrement",     "Increment",     "HideTooltip",
    "ShowTooltip",   "ReplaceSelectedText", "ScrollDown",
    "ScrollLeft",    "ScrollRight",   "ScrollUp",
    "ScrollIntoView", "ScrollToPoint", "SetScrollOffset",
    "SetTextSelection", "SetSequentialFocusNavigationStartingPoint", "SetValue",
    "ShowContextMenu",
};
inline constexpr std::size_t action_count = action_names.size();

enum class Toggled : std::uint8_t { none, off, on, mixed };

// A place in a text field's text: a run (a laid-out line) and a character in it.
struct TextPosition {
    std::uint64_t run = 0;
    std::size_t   index = 0;
    friend bool operator==(const TextPosition&, const TextPosition&) = default;
};
struct TextSelection {
    TextPosition anchor, focus;
    friend bool operator==(const TextSelection&, const TextSelection&) = default;
};
enum class Live : std::uint8_t { off, polite, assertive };
enum class Sorted : std::uint8_t { none, ascending, descending };

// A node as AccessKit models one.
struct Node {
    std::uint64_t              key = 0;
    std::string_view           role = "GenericContainer";  // AccessKit's name for it (static storage)
    std::string                label, description, value, url;
    std::optional<double>      number, min, max, step;
    std::optional<double>      scroll_x, scroll_x_max, scroll_y, scroll_y_max;
    std::optional<std::size_t> level, rows;
    std::optional<bool>        selected, expanded;
    Toggled                    toggled = Toggled::none;
    Live                       live = Live::off;
    Sorted                     sorted = Sorted::none;
    bool disabled = false, readonly = false, required = false, invalid = false, busy = false, hidden = false,
         modal = false, multiselectable = false, visited = false;
    std::uint32_t              actions = 0;       // bits of Action
    // The node's actions AccessKit has no name for (dismiss, a second of
    // activate / toggle / select): custom actions, told by `custom_number`.
    std::vector<std::string>   custom;
    // Logical pixels, in the node's own coordinates: where it is in its parent's is `origin` (AccessKit: its transform),
    // so a move is one node told — a row its list scrolled, not the row and every part of it. A scroll container's
    // children are in its content, which `scrolled` moves back (its own box is there too: at its offset).
    std::optional<Rect>  bounds;
    std::optional<Point> origin;            // its place in the nearest ancestor with bounds (its content)
    std::optional<Point> scrolled;          // a scroll container's offset
    std::vector<std::uint64_t> children;
    // A text field's selection (its caret when empty), over its runs; a run
    // (role TextRun, a laid-out line: its words in `value`) has each
    // character's bytes, place and advance along it.
    std::optional<TextSelection> selection;
    std::vector<std::uint8_t>  lengths;
    std::vector<float>         positions, widths;
    std::vector<std::uint8_t>  word_starts;
    bool                       rtl = false;
    std::uint64_t              next_on_line = 0, previous_on_line = 0;  // runs of one line (keys; 0: none)

    [[nodiscard]] bool has(Action a) const noexcept { return (actions >> static_cast<unsigned>(a)) & 1u; }
    void add(Action a) noexcept { actions |= 1u << static_cast<unsigned>(a); }
    friend bool operator==(const Node&, const Node&) = default;
};

// The number AccessKit knows a custom action by. It is the name's and not its place in a list: what a person chose is
// that action or none, whatever the node offers by then.
[[nodiscard]] std::int32_t custom_number(std::string_view name) noexcept;

// The 64-bit key of a node id (never 0).
[[nodiscard]] std::uint64_t key_of(std::string_view id) noexcept;
// What a semantic node is to assistive technology (its children's keys from
// their ids; `key_of` names them).
[[nodiscard]] Node describe(const SemanticNode& node);
// The node's own action that an AccessKit action means on it ("" none): the first in the registry's order that it offers, so
// a click is `activate` before `toggle` before `select`.
[[nodiscard]] std::string_view action_for(const SemanticNode& node, Action asked) noexcept;

// What a screen reader (or voice control, or a switch) asks of a node.
struct Request {
    std::uint64_t              target = 0;
    Action                     action = Action::click;
    std::int32_t               custom = -1;   // for Action::custom: the action's `custom_number`
    std::optional<std::string> text;          // set_value, replace_selected_text
    std::optional<double>      number;        // set_value
    std::optional<Point>       point;         // set_scroll_offset, scroll_to_point (logical pixels)
    std::optional<TextSelection> selection;   // set_text_selection
    bool                       page = false;  // scroll_*: by a page, else by a line
};

// What a request asks of a node, in the tree's own words: one of its actions, its arguments, what it does, and the answer that
// confirms it.
struct Act {
    std::string      name;
    Value            args;
    Effect           effect = Effect::reversible;
    std::string      answer;
    bool             person = false;  // only the person at the machine, by the host's own input (S-10)
};
// None: the node has no action for it. A selection in a text's runs is the host's to understand: it is not among them.
[[nodiscard]] std::optional<Act> act_of(const SemanticNode& node, const Request& request);

}  // namespace omui::accesskit
