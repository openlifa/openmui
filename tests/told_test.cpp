// What a node tells, in HTML and in AccessKit's model: the cases of conformance/T, and the rules they rest on.
import std;
import openmui.spec;
import nlohmann.json;
import boost.ut;

using namespace boost::ut::literals;
using boost::ut::expect;
using boost::ut::fatal;
namespace spec = omui::spec;
namespace kit = omui::accesskit;
using Json = nlohmann::json;

namespace {

spec::Value value_of(const Json& json) {
    if (json.is_boolean()) return json.get<bool>();
    if (json.is_number_integer()) return json.get<std::int64_t>();
    if (json.is_number()) return json.get<double>();
    if (json.is_string()) return json.get<std::string>();
    if (json.is_array()) {
        spec::Value::List out;
        for (const Json& one : json) out.push_back(value_of(one));
        return out;
    }
    if (json.is_object()) {
        spec::Value out{spec::Value::Map{}};
        for (auto one = json.begin(); one != json.end(); ++one) out.set(one.key(), value_of(one.value()));
        return out;
    }
    return {};
}

// The cases of this repository, wherever a test is run: above this file, or above where it runs.
Json cases(std::source_location here = std::source_location::current()) {
    for (const auto& from : {std::filesystem::absolute(here.file_name()).parent_path(), std::filesystem::current_path()})
        for (auto at = from; at.has_relative_path(); at = at.parent_path())
            if (std::ifstream file(at / "conformance/T/told.cases.xdef.json"); file) return Json::parse(file).at("case");
    return Json::array();
}

// A node by AccessKit's names for what it holds; written out here, and not by the table that is tested.
Json written(const kit::Node& node) {
    Json out{{"role", node.role}};
    const auto text = [&](const char* name, const std::string& value) { if (!value.empty()) out[name] = value; };
    const auto given = [&](const char* name, const auto& value) { if (value) out[name] = *value; };
    const auto flag = [&](const char* name, bool value) { if (value) out[name] = true; };
    text("label", node.label), text("description", node.description), text("value", node.value), text("url", node.url);
    given("numeric_value", node.number), given("min_numeric_value", node.min), given("max_numeric_value", node.max), given("numeric_value_step", node.step);
    given("scroll_x", node.scroll_x), given("scroll_y", node.scroll_y), given("scroll_x_max", node.scroll_x_max), given("scroll_y_max", node.scroll_y_max);
    given("level", node.level), given("row_count", node.rows), given("selected", node.selected), given("expanded", node.expanded);
    if (node.toggled == kit::Toggled::mixed) out["toggled"] = "mixed";
    else if (node.toggled != kit::Toggled::none) out["toggled"] = node.toggled == kit::Toggled::on;
    if (node.sorted != kit::Sorted::none) out["sort_direction"] = node.sorted == kit::Sorted::ascending ? "ascending" : "descending";
    if (node.live != kit::Live::off) out["live"] = node.live == kit::Live::polite ? "polite" : "assertive";
    flag("disabled", node.disabled), flag("read_only", node.readonly), flag("required", node.required), flag("invalid", node.invalid), flag("busy", node.busy);
    flag("hidden", node.hidden), flag("modal", node.modal), flag("multiselectable", node.multiselectable), flag("visited", node.visited);
    std::vector<std::string_view> actions;
    for (std::size_t index = 0; index < kit::action_count; ++index)
        if (node.has(static_cast<kit::Action>(index))) actions.push_back(kit::action_names[index]);
    std::ranges::sort(actions);
    if (!actions.empty()) out["actions"] = actions;
    if (!node.custom.empty()) out["custom"] = node.custom;
    return out;
}

kit::Request request_of(const Json& asked) {
    kit::Request request;
    request.action = static_cast<kit::Action>(std::ranges::find(kit::action_names, asked.at("by").get<std::string>()) - kit::action_names.begin());
    if (asked.contains("custom")) request.custom = kit::custom_number(asked["custom"].get<std::string>());
    if (asked.contains("number")) request.number = asked["number"].get<double>();
    if (asked.contains("text")) request.text = asked["text"].get<std::string>();
    if (asked.contains("point")) request.point = spec::Point{asked["point"][0].get<float>(), asked["point"][1].get<float>()};
    request.page = asked.value("page", false);
    return request;
}

}  // namespace

int main() {
    "the cases of conformance/T, in HTML"_test = [] {
        const Json all = cases();
        expect(fatal(all.size() > 30u)) << "the cases are read";
        for (const Json& one : all) {
            const auto name = one.at("case").get<std::string>();
            const auto node = spec::node_from_value(value_of(one.at("node")));
            expect(fatal(node.has_value())) << name;
            const auto found = spec::check(*node);
            if (one.contains("refused")) {
                const auto clause = one.at("refused").get<std::string>();
                expect(!found.empty() && std::ranges::all_of(found, [&](const auto& each) { return each.clause == clause; })) << name << ':' << (found.empty() ? "nothing found" : found.front().message);
                continue;
            }
            expect(found.empty()) << name << ':' << (found.empty() ? "" : found.front().message);
            Json said = Json::object();
            for (const auto& [key, value] : spec::aria_attributes(*node)) said[key] = value;
            expect(said == one.at("aria")) << name << ':' << said.dump() << "is not" << one.at("aria").dump();
        }
    };

    "the cases of conformance/T, in AccessKit's model"_test = [] {
        const Json all = cases();
        expect(fatal(all.size() > 30u)) << "the cases are read";
        for (const Json& one : all) {
            if (one.contains("refused")) continue;
            const auto name = one.at("case").get<std::string>();
            const auto node = spec::node_from_value(value_of(one.at("node")));
            expect(fatal(node.has_value())) << name;
            const Json said = written(kit::describe(*node));
            expect(said == one.at("accesskit")) << name << ':' << said.dump() << "is not" << one.at("accesskit").dump();
            for (const Json& asked : one.value("asked", Json::array())) {
                const auto act = kit::act_of(*node, request_of(asked));
                expect((act ? Json(act->name) : Json()) == asked.at("does")) << name << asked.dump();
                if (act && asked.contains("args")) expect(Json::parse(act->args.json()) == asked["args"]) << name << ':' << act->args.json();
            }
        }
    };

    "what a node offers is what comes back"_test = [] {
        for (const auto& info : spec::actions) {
            spec::SemanticNode node;
            node.id = "a/b", node.role = spec::Role::generic, node.name = "b";
            node.actions.push_back({.name = std::string(info.name), .effect = info.effect, .verb = {}, .answer = "yes", .args = {}, .person = false});
            const kit::Node told = kit::describe(node);
            if (info.name == "set_selection") {
                expect(told.actions == 0u) << "a text's runs are the host's";
                continue;
            }
            expect(told.actions != 0u) << info.name;
            for (std::size_t index = 0; index < kit::action_count; ++index) {
                kit::Request request;
                request.action = static_cast<kit::Action>(index), request.custom = kit::custom_number(info.name), request.number = 1, request.text = "x", request.point = spec::Point{1, 2};
                const auto act = kit::act_of(node, request);
                // A scroll to a point is the same as to an offset, and is not told of apart.
                if (request.action == kit::Action::scroll_to_point && info.name == "scroll_to") expect(act.has_value());
                else expect(act.has_value() == told.has(request.action)) << info.name << kit::action_names[index];
                if (act) expect(act->name == info.name && act->effect == info.effect && act->answer == "yes") << info.name;
            }
        }
    };

    "what was chosen is done, or nothing is"_test = [] {
        spec::SemanticNode node;
        node.id = "a/b", node.role = spec::Role::row, node.name = "b";
        for (const char* name : {"activate", "archive", "delete"}) node.actions.push_back({.name = name, .effect = spec::Effect::reversible, .verb = {}, .answer = {}, .args = {}, .person = false});
        kit::Request request;
        request.action = kit::Action::custom, request.custom = kit::custom_number("archive");
        expect(kit::act_of(node, request).value_or(kit::Act{}).name == "archive");
        node.actions.erase(node.actions.begin() + 1);
        expect(!kit::act_of(node, request).has_value()) << "it is not offered any more, and what stands in its place is not meant";
        request.custom = kit::custom_number("activate");
        expect(!kit::act_of(node, request).has_value()) << "a click is how that one is asked for";
        expect(kit::key_of("") != 0u && kit::key_of("a/b") != kit::key_of("a/c"));
    };

    "every state and property has a word in each translation, or says why not"_test = [] {
        const auto whole = [](const auto& row) { return !row.aria.empty() && !row.accesskit.empty() && (row.aria == "-" || row.accesskit == "-") == !row.why.empty(); };
        for (const auto& row : spec::states) expect(whole(row)) << row.name;
        for (const auto& row : spec::node_properties) expect(whole(row)) << row.name;
        for (const auto& row : spec::actions) expect((row.accesskit == "-") == !row.why.empty()) << row.name;
    };

    // Each case of the file is one fact; here every fact there is, on every role it may be on.
    "a fact is told once, and only if it is stated"_test = [] {
        for (std::size_t role = 0; role < spec::roles.size(); ++role) {
            spec::SemanticNode node;
            node.id = "a/b";
            node.role = static_cast<spec::Role>(role);
            node.name = "b";
            const auto bare = spec::told(node);
            for (std::size_t state = 0; state < spec::states.size(); ++state) {
                auto with = node;
                with.states.set(static_cast<spec::State>(state));
                std::set<std::string_view> names;
                for (const auto& fact : spec::told(with)) expect(names.insert(fact.name).second) << spec::roles[role].name << fact.name;
                const auto& info = spec::states[state];
                const bool says = spec::told(with) != bare;
                expect(says == (info.aria != "-" || info.accesskit != "-")) << spec::roles[role].name << info.name;
            }
            for (const auto& info : spec::node_properties) {
                if (!info.roles.empty() && std::ranges::find(info.roles, node.role) == info.roles.end()) continue;
                auto with = node;
                with.properties.set(info.name, "x");
                expect((spec::told(with) != bare) == (info.aria != "-" || info.accesskit != "-")) << spec::roles[role].name << info.name;
            }
        }
    };
}
