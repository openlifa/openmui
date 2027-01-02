// openmui.accesskit:reading --- a program's tree, as it says it over a connection, and a window of it as AccessKit's.
export module openmui.accesskit:reading;

import std;
import mcpplibs.mwrap.accesskit;
import openmui.spec;

export namespace omui::accesskit {

// What a program may say at most. What is beyond one ends the conversation.
struct Limits {
    std::size_t nodes = 50'000;
    std::size_t depth = 256;             // of the tree, and of a value
    std::size_t text = 64 * 1024;        // bytes of a name, a description, a text in a value
    std::size_t message = 16 << 20;      // bytes of a line
    std::size_t kept = 64 << 20;         // bytes held here: of the whole tree, and of one line while it is read
};

// A conversation with one program, of which the tree is one. Lines go out by `says` and come in by `hears`; nothing waits here.
// A reading and its views are of one thread; whoever is asked for a tree on another (an adapter's) holds a lock.
class Reading {
public:
    explicit Reading(Limits limits = {});
    Reading(const Reading&) = delete;
    Reading& operator=(const Reading&) = delete;

    // The next line to say, without its end; none: nothing for now.
    [[nodiscard]] std::optional<std::string> says();
    // A line of the program's. An error is why it is none, or what it is beyond.
    [[nodiscard]] std::expected<void, std::string> hears(std::string_view line);

    // Whether the tree was told, and how often it changed since. An answer counts when all of it has come: a program may
    // give it in several records.
    [[nodiscard]] bool          known() const noexcept { return known_; }
    [[nodiscard]] std::uint64_t revision() const noexcept { return revision_; }
    [[nodiscard]] const SemanticNode* node(std::string_view id) const;
    [[nodiscard]] std::size_t   size() const noexcept { return nodes_.size(); }

private:
    friend class View;
    enum class Asked : std::uint8_t { snapshot, wait, changes, act };
    struct Held {
        SemanticNode  node;
        std::uint64_t key = 0;       // given here: what a program could make two nodes of is no key
        std::uint64_t revision = 0;  // when it changed last
        std::size_t   kept = 0;      // the bytes it holds
    };
    struct Hash {
        using is_transparent = void;
        std::size_t operator()(std::string_view text) const noexcept { return std::hash<std::string_view>{}(text); }
    };
    std::string line(Asked what, Value request);
    [[nodiscard]] std::expected<void, std::string> put(const Value& node);
    [[nodiscard]] std::expected<void, std::string> took(Asked what, const Value& data);

    Limits                                                         limits_;
    std::unordered_map<std::string, Held, Hash, std::equal_to<>>   nodes_;
    std::unordered_map<std::uint64_t, std::string>                 ids_;
    std::uint64_t                                                  keys_ = 0, revision_ = 0, number_ = 0;
    std::map<std::uint64_t, Asked>                                 asked_;
    std::deque<std::string>                                        waits_;   // lines to say
    std::size_t                                                    kept_ = 0;      // the bytes of all nodes
    bool                                                           known_ = false;
    bool                                                           midway_ = false;  // an answer of which more is to come
    bool                                                           late_ = false;  // nothing changed for as long as was waited
};

// One window: the part of a program's tree whose picture it is.
class View {
public:
    // `root`: the node the picture is of; "": the tree's own, the node that is nobody's child. `name`: the window's title,
    // where it has one.
    View(Reading& reading, std::string root, std::string name = {});

    // What the program said since. An error: it is no tree --- a node has two places, or lies too deep ---. From then on this
    // window is a window alone, and every further call says the same.
    [[nodiscard]] std::expected<void, std::string> refresh();
    void rename(std::string name);

    // For AccessKit, which takes them. `whole` is for who begins to listen, at any time; of a window that is not known yet, or
    // is no tree, it is the window alone. `changed` is what `refresh` found new, and is asked for when it did (`has_changed`).
    [[nodiscard]] accesskit_tree_update* whole(float scale = 1) const;
    [[nodiscard]] accesskit_tree_update* changed(float scale = 1);
    [[nodiscard]] bool                   has_changed() const noexcept { return !fresh_.empty() || focus_moved_ || alone_changed_; }

    // What the screen reader asks is said to the program, if its effect is no higher than `most`. Else why not.
    std::expected<Act, std::string> asks(const Request& request, Effect most);

    [[nodiscard]] std::size_t   size() const noexcept { return told_.size(); }
    [[nodiscard]] std::uint64_t focus() const noexcept { return focus_; }
    [[nodiscard]] std::uint64_t root() const noexcept { return root_key_; }
    [[nodiscard]] const Node*   node(std::uint64_t key) const;

private:
    struct Place {
        const Reading::Held*       held;
        std::vector<std::uint64_t> children;
    };
    [[nodiscard]] std::expected<std::vector<Place>, std::string> places(std::string_view root) const;
    [[nodiscard]] std::string top() const;

    Reading&                                 reading_;
    std::string                              root_, name_;
    std::string                              found_;    // where `root_` is the tree's own: which that is now
    std::string                              refused_;  // why it is no tree
    std::uint64_t                            root_key_ = 0, focus_ = 0, seen_ = 0;
    std::unordered_map<std::uint64_t, Node>  told_;
    std::unordered_set<std::uint64_t>        fresh_;
    bool                                     focus_moved_ = false, renamed_ = false;
    bool                                     alone_changed_ = false;  // the window alone is another than it was told
};

}  // namespace omui::accesskit
