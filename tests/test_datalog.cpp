#include "core/logic_engine.hpp"
#include "core/planner.hpp"
#include "core/unify.hpp"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const char* name) {
    if (!ok) {
        std::printf("FAIL %s\n", name);
        ++failures;
    }
}

bool has_fact(const rb::InferenceResult& result, const std::string& fact) {
    return std::find(result.known_facts.begin(), result.known_facts.end(), fact) != result.known_facts.end();
}

} // namespace

int main() {
    rb::Substitution substitution;
    check(rb::unify_atom("edge:?x:?y", "edge:a:b", substitution) && substitution["?x"] == "a" &&
              substitution["?y"] == "b",
          "unify/basic");
    rb::Substitution conflict;
    check(!rb::unify_atom("edge:?x:?x", "edge:a:b", conflict), "unify/repeated-variable");
    check(rb::substitute_atom("path:?x:?y", substitution) == "path:a:b", "unify/substitute");

    const rb::LogicEngine engine;
    const std::vector<std::string> facts{"edge:a:b", "edge:b:c", "edge:c:d", "edge:d:e"};
    const std::vector<rb::HornRule> rules{
        {{"edge:?x:?y"}, "path:?x:?y"},
        {{"edge:?x:?y", "path:?y:?z"}, "path:?x:?z"},
    };
    const auto result = engine.infer(facts, rules);
    check(!result.limit_reached, "datalog/no-limit");
    check(result.known_facts.size() == 14, "datalog/fact-count");
    check(has_fact(result, "path:a:b") && has_fact(result, "path:a:e") && has_fact(result, "path:d:e"),
          "datalog/derived");
    check(!has_fact(result, "path:e:a"), "datalog/direction");

    rb::KnowledgeBase knowledge;
    for (const auto& fact : facts) knowledge.facts.push_back(rb::SourcedFact{fact, 0});
    for (std::size_t i = 0; i < rules.size(); ++i) {
        knowledge.rules.push_back(rb::SourcedRule{rules[i], 100 + i});
    }
    const rb::Planner planner(knowledge);
    const auto plan = planner.plan("path:a:e");
    check(plan.success && !plan.steps.empty(), "planner/variable-success");
    if (!plan.steps.empty()) check(plan.steps.back().conclusion == "path:a:e", "planner/variable-last-conclusion");
    const auto impossible = planner.plan("path:e:a");
    check(!impossible.success, "planner/variable-impossible");

    const std::vector<rb::HornRule> neg_rules{
        {{"edge:?x:?y", "!blocked:?y"}, "safe:?x:?y"},
    };
    const auto neg_result = engine.infer({"edge:a:b", "edge:b:c", "blocked:b"}, neg_rules);
    check(has_fact(neg_result, "safe:b:c"), "negation/derives-unblocked");
    check(!has_fact(neg_result, "safe:a:b"), "negation/blocks");

    const std::vector<rb::HornRule> ground_neg{{{"bird:tweety", "!penguin:tweety"}, "can-fly:tweety"}};
    check(has_fact(engine.infer({"bird:tweety"}, ground_neg), "can-fly:tweety"), "negation/ground-derives");
    check(!has_fact(engine.infer({"bird:tweety", "penguin:tweety"}, ground_neg), "can-fly:tweety"),
          "negation/ground-blocks");

    if (failures == 0) std::printf("OK datalog\n");
    return failures == 0 ? 0 : 1;
}
