// What a node is in AccessKit's model and what is asked of it there: the cases of conformance/T for this translation, and that
// every action the registry has a word for comes back as itself.
import std;
import boost.ut;
import nlohmann.json;
import openmui.accesskit;

using namespace omui::accesskit;
using Json = nlohmann::json;

namespace {

Value value_of(const Json& json) {
    if (json.is_boolean()) return json.get<bool>();
    if (json.is_number_integer()) return json.get<std::int64_t>();
    if (json.is_number()) return json.get<double>();
    if (json.is_string()) return json.get<std::string>();
    if (json.is_array()) {
        Value::List out;
        for (const Json& one : json) out.push_back(value_of(one));
        return out;
    }
    if (json.is_object()) {
        Value out{Value::Map{}};
        for (auto one = json.begin(); one != json.end(); ++one) out.set(one.key(), value_of(one.value()));
        return out;
    }
    return {};
}

Json cases() {
    for (auto at = std::filesystem::current_path(); at.has_relative_path(); at = at.parent_path())
        if (std::ifstream file(at / "conformance/T/told.cases.xdef.json"); file) return Json::parse(file).at("case");
    return Json::array();
}

// A node by AccessKit's names for what it holds; written out here, and not by the table that is tested.
Json written(const Node& node) {
    Json out{{"role", node.role}};
    const auto text = [&](const char* name, const std::string& value) { if (!value.empty()) out[name] = value; };
    const auto given = [&](const char* name, const auto& value) { if (value) out[name] = *value; };
    const auto flag = [&](const char* name, bool value) { if (value) out[name] = true; };
    text("label", node.label), text("description", node.description), text("value", node.value), text("url", node.url);
    given("numeric_value", node.number), given("min_numeric_value", node.min), given("max_numeric_value", node.max), given("numeric_value_step", node.step);
    given("scroll_x", node.scroll_x), given("scroll_y", node.scroll_y), given("scroll_x_max", node.scroll_x_max), given("scroll_y_max", node.scroll_y_max);
    given("level", node.level), given("row_count", node.rows), given("selected", node.selected), given("expanded", node.expanded);
    if (node.toggled == Toggled::mixed) out["toggled"] = "mixed";
    else if (node.toggled != Toggled::none) out["toggled"] = node.toggled == Toggled::on;
    if (node.sorted != Sorted::none) out["sort_direction"] = node.sorted == Sorted::ascending ? "ascending" : "descending";
    if (node.live != Live::off) out["live"] = node.live == Live::polite ? "polite" : "assertive";
    flag("disabled", node.disabled), flag("read_only", node.readonly), flag("required", node.required), flag("invalid", node.invalid), flag("busy", node.busy);
    flag("hidden", node.hidden), flag("modal", node.modal), flag("multiselectable", node.multiselectable), flag("visited", node.visited);
    std::vector<std::string_view> actions;
    for (std::size_t index = 0; index < action_count; ++index)
        if (node.has(static_cast<Action>(index))) actions.push_back(action_names[index]);
    std::ranges::sort(actions);
    if (!actions.empty()) out["actions"] = actions;
    if (!node.custom.empty()) out["custom"] = node.custom;
    return out;
}

Request request_of(const Json& asked) {
    Request request;
    request.action = static_cast<Action>(std::ranges::find(action_names, asked.at("by").get<std::string>()) - action_names.begin());
    if (asked.contains("custom")) request.custom = asked["custom"].get<std::int32_t>();
    if (asked.contains("number")) request.number = asked["number"].get<double>();
    if (asked.contains("text")) request.text = asked["text"].get<std::string>();
    if (asked.contains("point")) request.point = Point{asked["point"][0].get<float>(), asked["point"][1].get<float>()};
    request.page = asked.value("page", false);
    return request;
}

}  // namespace

int main() {
    using namespace boost::ut;
    "the cases of conformance/T, in AccessKit's model"_test = [] {
        const Json all = cases();
        expect(fatal(all.size() > 30u)) << "the cases are read";
        for (const Json& one : all) {
            if (one.contains("refused")) continue;
            const auto name = one.at("case").get<std::string>();
            const auto node = omui::spec::node_from_value(value_of(one.at("node")));
            expect(fatal(node.has_value())) << name;
            const Json said = written(describe(*node));
            expect(said == one.at("accesskit")) << name << ':' << said.dump() << "is not" << one.at("accesskit").dump();
            for (const Json& asked : one.value("asked", Json::array())) {
                const auto act = act_of(*node, request_of(asked));
                expect((act ? Json(act->name) : Json()) == asked.at("does")) << name << asked.dump();
                if (act && asked.contains("args")) expect(Json::parse(act->args.json()) == asked["args"]) << name << ':' << act->args.json();
            }
        }
    };

    "what a node offers is what comes back"_test = [] {
        for (const auto& info : omui::spec::actions) {
            SemanticNode node;
            node.id = "a/b", node.role = Role::generic, node.name = "b";
            node.actions.push_back({.name = std::string(info.name), .effect = info.effect, .verb = {}, .answer = "yes", .args = {}, .person = false});
            const Node told = describe(node);
            if (info.name == "set_selection") {
                expect(told.actions == 0u) << "a text's runs are the host's";
                continue;
            }
            expect(told.actions != 0u) << info.name;
            for (std::size_t index = 0; index < action_count; ++index) {
                Request request;
                request.action = static_cast<Action>(index), request.custom = 0, request.number = 1, request.text = "x", request.point = Point{1, 2};
                const auto act = act_of(node, request);
                // A scroll to a point is the same as to an offset, and is not told of apart.
                if (request.action == Action::scroll_to_point && info.name == "scroll_to") expect(act.has_value());
                else expect(act.has_value() == told.has(request.action)) << info.name << action_names[index];
                if (act) expect(act->name == info.name && act->effect == info.effect && act->answer == "yes") << info.name;
            }
        }
    };
}
