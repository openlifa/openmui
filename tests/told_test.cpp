// What a node tells, and its words in HTML: the cases of conformance/T that are for this translation, and the rules they rest on.
import std;
import openmui.spec;
import nlohmann.json;
import boost.ut;

using namespace boost::ut::literals;
using boost::ut::expect;
using boost::ut::fatal;
namespace spec = omui::spec;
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

// The cases, wherever beneath the repository a test is run.
Json cases() {
    for (auto at = std::filesystem::current_path(); at.has_relative_path(); at = at.parent_path())
        if (std::ifstream file(at / "conformance/T/told.cases.xdef.json"); file) return Json::parse(file).at("case");
    return Json::array();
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
