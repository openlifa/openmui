// openmui.spec:told — what a node tells who reads it, and its words in HTML (S-19).
//
// A reading of the tree for a person's assistive technology is a translation: each state and each property has a word
// in it, a column of the registry. What is to be decided before a word is looked up — that a switch is also said to be
// off, that a heading has a level — is decided here once, for every translation alike.
export module openmui.spec:told;

import std;
import :registry;
import :value;
import :node;

export namespace omui::spec {

// One thing a node tells of itself, with its word in each translation ("-": none).
struct Fact {
    std::string_view name;       // the tree's own: `name`, `description`, `value`, a state's, a property's
    std::string_view aria;
    std::string_view accesskit;
    Value            value;

    friend bool operator==(const Fact& a, const Fact& b) noexcept { return a.name == b.name && a.value == b.value; }
};

// What a node tells, in the order name, description, value, states, properties.
//
//     checked    on a role that `tells` it: true, false or "mixed"; elsewhere where it is stated
//     selected   on a role that `tells` it, and on a node that offers `select`: true or false
//     expanded   true; false where the node is `collapsible` or offers `expand`
//     value      a number on a role whose value is one, within `min` and `max`; else what the node shows, as text
[[nodiscard]] std::vector<Fact> told(const SemanticNode& node);

// A value as text: a text, a number in its shortest form; empty for what is neither.
[[nodiscard]] std::string words(const Value& value);

// A node's attributes in HTML: its role, its name, what it tells (and that it can take the focus), sorted by name.
// What a page's own elements say — where a link leads, a list's first number — belongs to who writes the element.
[[nodiscard]] std::vector<std::pair<std::string, std::string>> aria_attributes(const SemanticNode& node);

}  // namespace omui::spec
