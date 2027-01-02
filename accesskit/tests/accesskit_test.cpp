// A program's tree as the screen reader has it: what is told AccessKit, what is asked back, and what ends a conversation.
import std;
import boost.ut;
import openmui.accesskit;
import mcpplibs.mwrap.accesskit;

using namespace omui::accesskit;

namespace {

SemanticNode node(std::string id, Role role, std::string name, std::vector<std::string> children = {}) {
    SemanticNode out;
    out.id = std::move(id), out.role = role, out.name = std::move(name), out.children = std::move(children);
    return out;
}

// A program at the other end: it answers as openmui.tree@0.1 does.
struct Program {
    std::map<std::string, SemanticNode> nodes;
    std::vector<std::string>            order;
    std::optional<std::string>          waits;  // the number of the request that waits for a change
    std::vector<std::string>            acts;
    Reading&                            reading;

    void add(SemanticNode one) { order.push_back(one.id), nodes[one.id] = std::move(one); }
    static std::string records(const std::string& re, const std::string& data) {
        return std::format("{{\"kind\":\"data\",\"data\":{},\"re\":{}}}\n{{\"kind\":\"result\",\"exitCode\":0,\"re\":{}}}", data, re, re);
    }
    std::expected<void, std::string> say(const std::string& lines) {
        for (const auto line : lines | std::views::split('\n'))
            if (auto heard = reading.hears(std::string_view(line)); !heard) return heard;
        return {};
    }
    // Answers what was asked; the error of a line that was no answer.
    std::expected<void, std::string> answers(const SemanticDelta& changes = {}) {
        while (const auto line = reading.says()) {
            const auto at = line->find("\"re\":");
            const std::string re = line->substr(at + 5, line->find_first_of(",}", at) - at - 5);
            std::expected<void, std::string> heard;
            if (line->contains("\"op\":\"snapshot\"")) {
                Value::List list;
                for (const auto& id : order) list.push_back(omui::spec::to_value(nodes.at(id)));
                heard = say(records(re, Value{}.set("revision", 1).set("total", std::int64_t(list.size())).set("nodes", Value(list)).json()));
            } else if (line->contains("\"op\":\"changes\"")) heard = say(records(re, omui::spec::to_value(changes).json()));
            else if (line->contains("\"op\":\"wait\"")) waits = re;
            else acts.push_back(*line), heard = say(std::format("{{\"kind\":\"result\",\"exitCode\":0,\"re\":{}}}", re));
            if (!heard) return heard;
        }
        return {};
    }
    std::expected<void, std::string> changed(SemanticDelta changes) {
        changes.revision = 2;
        if (auto heard = say(records(*std::exchange(waits, std::nullopt), "{}")); !heard) return heard;
        return answers(changes);
    }
};

std::string text_of(accesskit_tree_update* update) {
    char* text = accesskit_tree_update_debug(update);
    std::string out = text;
    accesskit_string_free(text), accesskit_tree_update_free(update);
    return out;
}
std::size_t count(const std::string& in, std::string_view what) {
    std::size_t n = 0;
    for (std::size_t at = 0; (at = in.find(what, at)) != std::string::npos; at += what.size()) ++n;
    return n;
}
Request asks(const View& view, std::string_view label, Action action) {
    Request request;
    request.action = action;
    for (std::uint64_t key = 1; key < 100; ++key)
        if (const Node* at = view.node(key); at && (at->label == label || at->value == label)) request.target = key;
    return request;
}

// Every node of the window is in it once, beneath its root, and so is what has the focus; or it is the window alone.
bool one_tree(const View& view) {
    if (view.size() == 0) return view.root() == 0 && view.focus() == 0;
    std::set<std::uint64_t>    seen{view.root()};
    std::vector<std::uint64_t> open{view.root()};
    while (!open.empty()) {
        const Node* at = view.node(open.back());
        open.pop_back();
        if (!at) return false;
        for (const auto child : at->children)
            if (seen.insert(child).second) open.push_back(child);
            else return false;
    }
    return seen.size() == view.size() && seen.contains(view.focus());
}

// A window with a heading, a button that deletes, a switch and a slider.
void fill(Program& program) {
    program.add(node("app", Role::application, "Notes", {"app/title", "app/delete", "app/wake", "app/loud"}));
    auto title = node("app/title", Role::heading, "Today");
    title.properties.set("level", 2);
    program.add(title);
    auto remove = node("app/delete", Role::button, "Delete");
    remove.states.set(State::focusable).set(State::focused);
    remove.actions.push_back({.name = "activate", .effect = Effect::irreversible, .verb = {}, .answer = "yes", .args = {}, .person = false});
    remove.bounds = Rect{10, 20, 80, 32};
    program.add(remove);
    auto wake = node("app/wake", Role::switch_, "Wake me");
    wake.actions.push_back({.name = "toggle", .effect = Effect::reversible, .verb = {}, .answer = {}, .args = {}, .person = false});
    wake.actions.push_back({.name = "sign", .effect = Effect::reversible, .verb = {}, .answer = {}, .args = {}, .person = true});
    program.add(wake);
    auto loud = node("app/loud", Role::slider, "Loudness");
    loud.value = 0.5;
    loud.properties.set("min", 0.0).set("max", 1.0);
    loud.actions.push_back({.name = "set_value", .effect = Effect::reversible, .verb = {}, .answer = {}, .args = {{"value", "f64"}}, .person = false});
    program.add(loud);
}

}  // namespace

int main() {
    using namespace boost::ut;  // here alone: its `==' and `&&' are not the language's
    "a window is told as it is, and then what changed"_test = [] {
        Reading reading;
        Program program{.reading = reading};
        View view{reading, "app", "Notes — today"};
        expect(view.refresh().has_value() && !view.has_changed() && view.size() == 0u);
        const auto alone = text_of(view.whole());
        expect(alone.contains("Window") && alone.contains("Notes — today") && count(alone, "role") == 1u) << "nobody knows it yet: the window alone";
        fill(program);
        expect(program.answers().has_value() && program.waits.has_value()) << "the tree, and then to wait for a change";
        expect(view.refresh().has_value() && view.has_changed() && view.size() == 5u);
        const auto all = text_of(view.whole(2));
        for (const std::string_view word : {"Window", "Heading", "Today", "Button", "Delete", "Switch", "Wake me", "Slider", "Loudness"}) expect(all.contains(word)) << word;
        expect(view.node(view.focus())->label == "Delete") << "the focus is the program's";
        (void)text_of(view.changed());
        expect(view.refresh().has_value() && !view.has_changed()) << "nothing is told twice";

        auto wake = program.nodes["app/wake"];
        wake.states.set(State::checked);
        expect(program.changed({.updated = {wake}}).has_value() && view.refresh().has_value() && view.has_changed());
        const auto changed = text_of(view.changed());
        expect(changed.contains("Wake me") && !changed.contains("Loudness")) << "the node alone: " << changed;
        auto app = program.nodes["app"];
        app.children = {"app/title", "app/more"};
        expect(program.changed({.added = {node("app/more", Role::text, "One more")}, .removed = {"app/delete", "app/wake", "app/loud"}, .updated = {app}}).has_value());
        expect(view.refresh().has_value() && view.size() == 3u && view.focus() == 1u) << "what had the focus is gone: the window has it";
        expect(text_of(view.changed()).contains("One more"));
    };

    "what the screen reader asks is the node's own action, within what it may"_test = [] {
        Reading reading;
        Program program{.reading = reading};
        fill(program);
        View view{reading, "app"};
        expect(program.answers().has_value() && view.refresh().has_value());
        const auto toggled = view.asks(asks(view, "Wake me", Action::click), Effect::reversible);
        expect(toggled.has_value() && toggled->name == "toggle" && toggled->effect == Effect::reversible);
        expect(!view.asks(asks(view, "Delete", Action::click), Effect::reversible).has_value()) << "what cannot be taken back is beyond this reader";
        expect(view.asks(asks(view, "Delete", Action::click), Effect::irreversible).has_value());
        auto louder = asks(view, "Loudness", Action::set_value);
        louder.number = 0.75;
        expect(view.asks(louder, Effect::reversible).has_value());
        auto custom = asks(view, "Wake me", Action::custom);
        custom.custom = custom_number("sign");
        expect(!view.asks(custom, Effect::external).has_value()) << "the person's alone";
        expect(!view.asks(asks(view, "Today", Action::click), Effect::external).has_value()) << "a heading does nothing";
        Request nobody;
        nobody.target = 999;
        expect(!view.asks(nobody, Effect::external).has_value());
        expect(program.answers().has_value() && program.acts.size() == 3u);
        expect(program.acts[0].contains(R"("node":"app/wake","action":"toggle")") && program.acts[1].contains(R"("action":"activate","answer":"yes")")
               && program.acts[2].contains(R"("action":"set_value","args":{"value":0.75})")) << program.acts[0] << program.acts[1] << program.acts[2];
    };

    "two windows of one program, each its own part"_test = [] {
        Reading reading;
        Program program{.reading = reading};
        program.add(node("app", Role::application, "Notes", {"app/a", "app/b"}));
        program.add(node("app/a", Role::group, "First", {"app/a/x"}));
        program.add(node("app/a/x", Role::text, "in the first"));
        program.add(node("app/b", Role::group, "Second"));
        View first{reading, "app/a", "One"}, second{reading, "app/b", "Two"}, all{reading, ""};
        expect(program.answers().has_value() && first.refresh().has_value() && second.refresh().has_value() && all.refresh().has_value());
        expect(first.size() == 2u && second.size() == 1u && all.size() == 4u);
        expect(text_of(first.whole()).contains("in the first") && !text_of(second.whole()).contains("in the first"));
        Request hidden = asks(first, "in the first", Action::focus);
        expect(!second.asks(hidden, Effect::external).has_value()) << "a window asks of its own alone";
    };

    "a tree that is none is not told"_test = [] {
        const auto refused = [](std::vector<SemanticNode> nodes, Limits limits = {}) {
            Reading reading{limits};
            Program program{.reading = reading};
            for (auto& one : nodes) program.add(std::move(one));
            View view{reading, "app"};
            if (auto heard = program.answers(); !heard) return heard.error();
            auto good = view.refresh();
            if (good) (void)text_of(view.whole());
            return good ? std::string() : good.error();
        };
        expect(refused({node("app", Role::application, "", {"app/a", "app/b"}), node("app/a", Role::group, "", {"app/c"}), node("app/b", Role::group, "", {"app/c"}), node("app/c", Role::text, "x")}).contains("two places"));
        expect(refused({node("app", Role::application, "", {"app/a"}), node("app/a", Role::group, "", {"app"})}).contains("two places")) << "one in itself";
        expect(refused({node("app", Role::application, "", {"app/a", "app/a"}), node("app/a", Role::text, "x")}).contains("two places"));
        expect(refused({node("app", Role::application, "", {"app/gone"})}).empty()) << "a child that was not told is left out";
        std::vector<SemanticNode> deep;
        for (int i = 0; i < 300; ++i) deep.push_back(node(std::format("{}", i == 0 ? "app" : std::format("n{}", i)), Role::group, "", {std::format("n{}", i + 1)}));
        expect(refused(deep).contains("deeper than 256"));
        expect(refused({node("app", Role::application, std::string(70'000, 'x'))}).contains("more than 65536"));
        std::vector<SemanticNode> many;
        for (int i = 0; i < 20; ++i) many.push_back(node(std::format("n{}", i), Role::text, "x"));
        expect(refused(many, {.nodes = 10}).contains("more than 10 nodes"));
    };

    "a window of which the tree is none any more is a window alone"_test = [] {
        Reading reading;
        Program program{.reading = reading};
        program.add(node("app", Role::application, "x", {"a", "b", "c"}));
        for (const char* id : {"a", "b", "c"}) program.add(node(id, Role::text, id));
        View view{reading, "app", "Notes"};
        expect(program.answers().has_value() && view.refresh().has_value() && view.size() == 4u);
        (void)text_of(view.changed());
        expect(program.changed({.updated = {node("b", Role::group, "b", {"a"})}}).has_value());
        expect(!view.refresh().has_value() && view.size() == 0u && view.has_changed() && one_tree(view));
        const auto alone = text_of(view.changed());
        expect(alone.contains("Notes") && count(alone, "role") == 1u && !view.has_changed()) << alone;
        expect(!view.refresh().has_value() && count(text_of(view.whole()), "role") == 1u) << "and it stays one";
        expect(!view.asks(asks(view, "a", Action::focus), Effect::external).has_value());
    };

    "an answer in several records counts when all of it has come"_test = [] {
        Reading reading;
        (void)reading.says();
        View view{reading, "", "Notes"};
        const auto hears = [&](std::string_view line) { return reading.hears(line).has_value(); };
        expect(hears(R"({"kind":"data","data":{"nodes":[{"id":"app/b","role":"button","name":"the button"}]},"re":1})") && !reading.known());
        view.rename("Notes — today");
        expect(view.refresh().has_value() && view.size() == 0u && view.has_changed()) << "nothing of it is known yet but its name";
        expect(text_of(view.changed()).contains("today") && !view.has_changed());
        expect(hears(R"({"kind":"data","data":{"nodes":[{"id":"app","role":"application","name":"all","children":["app/b"]}]},"re":1})"));
        expect(hears(R"({"kind":"result","exitCode":0,"re":1})") && reading.known() && view.refresh().has_value() && view.size() == 2u);
        // The root becomes a child: the tree's own is the one it is in.
        (void)reading.says();
        expect(hears(R"({"kind":"result","exitCode":0,"re":2})") && reading.says().has_value());
        expect(hears(R"({"kind":"data","data":{"added":[{"id":"shell","role":"window","children":["app"]}]},"re":3})"));
        expect(view.refresh().has_value() && view.size() == 2u) << "more may come";
        expect(hears(R"({"kind":"result","exitCode":0,"re":3})") && view.refresh().has_value() && view.size() == 3u && one_tree(view));
    };

    "a late choice is what was chosen, or nothing"_test = [] {
        Reading reading;
        Program program{.reading = reading};
        const auto with = [](std::vector<std::string> names) {
            auto one = node("app", Role::application, "x");
            for (auto& name : names) one.actions.push_back({.name = name, .effect = Effect::irreversible, .verb = {}, .answer = "yes", .args = {}, .person = false});
            return one;
        };
        program.add(with({"archive", "delete"}));
        View view{reading, "app"};
        expect(program.answers().has_value() && view.refresh().has_value());
        Request request;
        request.target = view.root(), request.action = Action::custom, request.custom = custom_number("archive");
        expect(program.changed({.updated = {with({"delete"})}}).has_value());
        expect(!view.asks(request, Effect::external).has_value()) << "it is not offered any more";
        expect(program.answers().has_value() && program.acts.empty());
    };

    "what one program keeps here has a bound"_test = [] {
        const auto kept = [](int nodes, std::size_t texts, Limits limits) {
            Reading reading{limits};
            (void)reading.says();
            std::string many;
            for (std::size_t i = 0; i < texts; ++i) many += std::format("{}\"{}\"", i ? "," : "", std::string(1000, 'x'));
            int taken = 0;
            while (taken < nodes && reading.hears(std::format(R"({{"kind":"data","data":{{"nodes":[{{"id":"n{}","role":"button","properties":{{"a.b":[{}]}}}}]}},"re":1}})", taken, many))) ++taken;
            return taken;
        };
        expect(kept(60, 100, {}) == 60) << "a large tree is one";
        expect(kept(60, 100, {.kept = 1 << 20}) < 12) << "ten such nodes are a mebibyte";
        expect(kept(1, 2000, {.kept = 1 << 20}) == 0) << "and so is one line, while it is read";
        // The same node told again keeps no more than once.
        Reading reading{{.kept = 1 << 20}};
        (void)reading.says();
        bool all = true;
        for (int i = 0; i < 1000; ++i) all = all && reading.hears(std::format(R"({{"kind":"data","data":{{"nodes":[{{"id":"n","role":"button","name":"{}"}}]}},"re":1}})", std::string(10'000, 'x')));
        expect(all);
    };

    "a line that is no answer ends the conversation"_test = [] {
        const auto heard = [](std::string_view line, Limits limits = {}) {
            Reading reading{limits};
            (void)reading.says();
            return reading.hears(line).has_value();
        };
        expect(heard(R"({"kind":"data","data":{"nodes":[{"id":"app","role":"application"}]},"re":1})"));
        expect(heard(R"({"kind":"data","data":{"nodes":[{"id":"app","role":"hologram"}]},"re":1})")) << "a role of later: less is said of it";
        expect(heard(R"({"kind":"notice","text":"hello"})")) << "news";
        expect(!heard("") && !heard("[]") && !heard("{\"kind\":") && !heard(R"({"re":1})"));
        expect(!heard(R"({"kind":"result","exitCode":0,"re":7})") && !heard(R"({"kind":"result","exitCode":0,"re":-1})")) << "nobody asked";
        expect(!heard(R"({"kind":"result","exitCode":1,"re":1})")) << "no tree";
        expect(!heard(R"({"kind":"data","data":{"nodes":[{"role":"button"}]},"re":1})") && !heard(R"({"kind":"data","data":{"nodes":[]},"re":1})") && !heard(R"({"kind":"data","data":7,"re":1})"));
        expect(!heard(R"({"kind":"notice","text":"hello"})", {.message = 8}));
        // A wait that ends because nothing changed is no end.
        const auto waited = [](std::string_view code) {
            Reading reading;
            (void)reading.says();
            (void)reading.hears(R"({"kind":"data","data":{"nodes":[{"id":"app","role":"application"}]},"re":1})");
            (void)reading.hears(R"({"kind":"result","exitCode":0,"re":1})");
            (void)reading.says();
            (void)reading.hears(std::format(R"({{"kind":"error","code":"{}","text":"","re":2}})", code));
            return reading.hears(R"({"kind":"result","exitCode":3,"re":2})").has_value() && reading.says().has_value();
        };
        expect(waited("timeout") && !waited("invalid-argument"));
        std::string deep = R"({"kind":"data","data":{"nodes":[{"id":"app","role":"group","value":)" + std::string(100'000, '[') + std::string(100'000, ']') + "}]},\"re\":1}";
        expect(!heard(deep)) << "a value without an end of depth";
    };

    "whatever comes, what AccessKit is told is one tree"_test = [] {
        std::mt19937 random(11);
        int  trees = 0;
        bool whole = true;
        for (int turn = 0; turn < 3000; ++turn) {
            Reading reading;
            Program program{.reading = reading};
            const int n = 1 + int(random() % 8);
            const auto some = [&] {
                auto one = node(random() % 4 ? std::format("n{}", random() % n) : "app", static_cast<Role>(random() % omui::spec::roles.size()), "x");
                for (int i = int(random() % 3); i > 0; --i) one.children.push_back(std::format("n{}", random() % (n + 1)));
                if (random() % 5 == 0) one.states.set(State::focused);
                return one;
            };
            program.add(node("app", Role::application, "x", {"n0"}));
            for (int i = 0; i < n; ++i) program.add(some());
            View view{reading, "app"};
            if (!program.answers()) continue;
            for (int step = 0; step < 4; ++step) {
                if (view.refresh()) ++trees;
                whole = whole && one_tree(view);
                (void)text_of(view.whole()), (void)text_of(view.changed());  // after a refusal too: an adapter asks when it likes
                SemanticDelta delta;
                for (int i = int(random() % 3); i > 0; --i) delta.updated.push_back(some());
                if (random() % 3 == 0) delta.removed.push_back(std::format("n{}", random() % n));
                if (!program.changed(delta)) break;
            }
        }
        expect(whole && trees > 1000) << trees;
    };
}
