#include "core/logic_engine.hpp"

#include <algorithm>
#include <cstdio>
#include <stdexcept>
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
    const rb::LogicEngine engine;
    const std::vector<std::string> initial{"bird:tweety", "bird:tweety"};
    // Reverse dependency order exercises repeat-until-stable inference rounds.
    const std::vector<rb::HornRule> rules{
        {{"animal:tweety"}, "mortal:tweety"},
        {{"bird:tweety"}, "animal:tweety"},
        {{"mortal:tweety"}, "subject-to-aging:tweety"},
        {{"missing"}, "must-not-appear"},
    };
    const auto result = engine.infer(initial, rules);
    check(!result.limit_reached, "closure/no-limit");
    check(result.known_facts.size() == 4, "closure/deduplicate-and-count");
    check(has_fact(result, "subject-to-aging:tweety"), "closure/transitive-result");
    check(!has_fact(result, "must-not-appear"), "closure/missing-premise");
    check(result.derivations.size() == 3, "closure/explanation-count");
    if (result.derivations.size() == 3) {
        check(result.derivations[0].rule_index == 1 && result.derivations[0].round == 1,
              "explanation/first-rule");
        check(result.derivations[1].rule_index == 0 && result.derivations[1].round == 2,
              "explanation/second-round");
        check(result.derivations[2].rule_index == 2 && result.derivations[2].round == 2,
              "explanation/third-rule");
    }
    const auto repeated = engine.infer(initial, rules);
    check(repeated.known_facts == result.known_facts, "determinism/facts");
    check(repeated.derivations.size() == result.derivations.size(), "determinism/derivation-count");

    const std::vector<rb::HornRule> cyclic{
        {{"p"}, "q"},
        {{"q"}, "p"},
    };
    const auto cycle_result = engine.infer({"p"}, cyclic);
    check(!cycle_result.limit_reached && cycle_result.known_facts.size() == 2,
          "cycle/terminates-at-fixed-point");

    const auto derived_limit = engine.infer({"a"}, {{{"a"}, "b"}, {{"b"}, "c"}}, 1);
    check(derived_limit.limit_reached, "limit/derived-facts");
    check(has_fact(derived_limit, "b") && !has_fact(derived_limit, "c"), "limit/retains-valid-prefix");

    const auto round_limit = engine.infer({"a"}, {{{"b"}, "c"}, {{"a"}, "b"}}, 10, 1);
    check(round_limit.limit_reached && has_fact(round_limit, "b") && !has_fact(round_limit, "c"),
          "limit/rounds");

    bool rejected_empty_fact = false;
    try {
        static_cast<void>(engine.infer({""}, {}));
    } catch (const std::invalid_argument&) {
        rejected_empty_fact = true;
    }
    check(rejected_empty_fact, "validation/empty-fact");

    bool rejected_empty_premises = false;
    try {
        static_cast<void>(engine.infer({}, {{{}, "unconditional"}}));
    } catch (const std::invalid_argument&) {
        rejected_empty_premises = true;
    }
    check(rejected_empty_premises, "validation/empty-premises");

    if (failures == 0) std::printf("test_logic_engine: all passed\n");
    return failures == 0 ? 0 : 1;
}
