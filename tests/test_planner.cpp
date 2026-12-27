#include "core/planner.hpp"

#include <cstdio>
#include <string>

namespace {

int failures = 0;

void check(bool ok, const char* name) {
    if (!ok) {
        std::printf("FAIL %s\n", name);
        ++failures;
    }
}

} // namespace

int main() {
    rb::KnowledgeBase knowledge;
    knowledge.facts = {
        {"bird:tweety", 0},
        {"small:tweety", 1},
    };
    knowledge.rules = {
        {rb::HornRule{{"bird:tweety"}, "can-fly:tweety"}, 2},
        {rb::HornRule{{"can-fly:tweety", "small:tweety"}, "owl-like:tweety"}, 3},
    };

    const rb::Planner planner(knowledge);

    const auto goal = planner.plan("owl-like:tweety");
    check(goal.success, "plan/success");
    check(goal.steps.size() == 2, "plan/step-count");
    check(goal.steps.size() == 2 && goal.steps[0].conclusion == "can-fly:tweety" &&
              goal.steps[0].rule_block_index == 2,
          "plan/step-order-first");
    check(goal.steps.size() == 2 && goal.steps[1].conclusion == "owl-like:tweety" &&
              goal.steps[1].rule_block_index == 3 && goal.steps[1].premises.size() == 2,
          "plan/step-order-second");

    const auto fact_goal = planner.plan("bird:tweety");
    check(fact_goal.success && fact_goal.steps.empty(), "plan/fact-goal");

    const auto unknown = planner.plan("zebra");
    check(!unknown.success && unknown.missing.size() == 1 && unknown.missing[0] == "zebra", "plan/unknown-goal");

    rb::KnowledgeBase cyclic;
    cyclic.rules = {
        {rb::HornRule{{"b"}, "a"}, 10},
        {rb::HornRule{{"a"}, "b"}, 11},
    };
    const rb::Planner cyclic_planner(cyclic);
    const auto cycle = cyclic_planner.plan("a");
    check(!cycle.success, "plan/cycle-rejected");

    if (failures == 0) std::printf("OK planner\n");
    return failures == 0 ? 0 : 1;
}
