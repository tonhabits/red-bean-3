#pragma once

#include "core/logic_engine.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace rb {

// Caller-supplied facts/rules carry the vault block indices that support them.
// This structure records provenance; it does not verify source credibility.
struct SourcedFact {
    std::string proposition;
    std::uint64_t source_block_index = 0;
};

struct SourcedRule {
    HornRule rule;
    std::uint64_t source_block_index = 0;
};

struct FactProvenance {
    std::string proposition;
    std::vector<std::uint64_t> supporting_block_indices;
};

struct GroundedInferenceResult {
    InferenceResult inference;
    std::vector<FactProvenance> provenance;
};

// Applies explicit rules to explicitly sourced propositions and propagates the
// supporting block IDs through each selected derivation. It is not a truth checker.
class GroundedReasoner {
  public:
    [[nodiscard]] GroundedInferenceResult infer(const std::vector<SourcedFact>& facts,
                                                const std::vector<SourcedRule>& rules,
                                                std::size_t max_derived_facts = 10000,
                                                std::size_t max_rounds = 10000) const;
};

} // namespace rb
