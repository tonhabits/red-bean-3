#include "core/grounded_reasoner.hpp"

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

const rb::FactProvenance* find_provenance(const rb::GroundedInferenceResult& result,
                                          const std::string& proposition) {
    for (const auto& entry : result.provenance) {
        if (entry.proposition == proposition) return &entry;
    }
    return nullptr;
}

} // namespace

int main() {
    const rb::GroundedReasoner reasoner;
    const std::vector<rb::SourcedFact> facts{
        {"bird:tweety", 4},
        {"bird:tweety", 5}, // Multiple source blocks support one proposition.
        {"small:tweety", 7},
    };
    const std::vector<rb::SourcedRule> rules{
        {{{"can-fly:tweety", "small:tweety"}, "owl-like:tweety"}, 13},
        {{{"bird:tweety"}, "can-fly:tweety"}, 12},
    };

    const auto result = reasoner.infer(facts, rules);
    check(!result.inference.limit_reached, "inference/no-limit");
    check(result.inference.known_facts.size() == 4, "inference/closure-count");

    const auto* direct = find_provenance(result, "bird:tweety");
    check(direct && direct->supporting_block_indices == std::vector<std::uint64_t>({4, 5}),
          "provenance/direct-multiple-sources");
    const auto* intermediate = find_provenance(result, "can-fly:tweety");
    check(intermediate && intermediate->supporting_block_indices == std::vector<std::uint64_t>({4, 5, 12}),
          "provenance/intermediate-rule-and-facts");
    const auto* conclusion = find_provenance(result, "owl-like:tweety");
    check(conclusion && conclusion->supporting_block_indices == std::vector<std::uint64_t>({4, 5, 7, 12, 13}),
          "provenance/transitive-support");

    const auto repeated = reasoner.infer(facts, rules);
    check(repeated.inference.known_facts == result.inference.known_facts, "determinism/facts");
    check(repeated.provenance.size() == result.provenance.size(), "determinism/provenance-count");
    if (repeated.provenance.size() == result.provenance.size()) {
        for (std::size_t i = 0; i < repeated.provenance.size(); ++i) {
            check(repeated.provenance[i].proposition == result.provenance[i].proposition &&
                      repeated.provenance[i].supporting_block_indices == result.provenance[i].supporting_block_indices,
                  "determinism/provenance");
        }
    }

    const auto limited = reasoner.infer(facts, rules, 1);
    check(limited.inference.limit_reached, "limit/reported");
    check(find_provenance(limited, "can-fly:tweety") != nullptr, "limit/derived-has-support");

    const auto supported_query = reasoner.query(facts, rules, "owl-like:tweety");
    check(supported_query.status == rb::GroundedQueryStatus::Supported &&
              supported_query.supporting_block_indices == std::vector<std::uint64_t>({4, 5, 7, 12, 13}),
          "query/supported-with-provenance");
    const auto missing_query = reasoner.query(facts, rules, "can-run:tweety");
    check(missing_query.status == rb::GroundedQueryStatus::NotFound &&
              missing_query.supporting_block_indices.empty(), "query/definitive-not-found");
    const auto limited_query = reasoner.query(facts, rules, "owl-like:tweety", 1);
    check(limited_query.status == rb::GroundedQueryStatus::Incomplete,
          "query/incomplete-never-claims-null");
    const auto direct_under_limit = reasoner.query(facts, rules, "bird:tweety", 1);
    check(direct_under_limit.status == rb::GroundedQueryStatus::Supported,
          "query/known-fact-survives-incomplete-closure");

    if (failures == 0) std::printf("test_grounded_reasoner: all passed\n");
    return failures == 0 ? 0 : 1;
}
