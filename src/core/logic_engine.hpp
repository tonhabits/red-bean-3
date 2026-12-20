#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace rb {

// A proposition is an opaque, exact identifier. The engine assigns no
// natural-language meaning or truth guarantee to a string.
struct HornRule {
    std::vector<std::string> premises;
    std::string conclusion;
};

struct Derivation {
    std::size_t rule_index = 0;
    std::size_t round = 0;
    std::vector<std::string> premises;
    std::string conclusion;
};

struct InferenceResult {
    std::vector<std::string> known_facts;
    std::vector<Derivation> derivations;
    bool limit_reached = false;
};

// Deterministic forward chaining over explicit propositional Horn rules.
// This module has no network, model-provider, vault, or process-global dependency.
class LogicEngine {
  public:
    [[nodiscard]] InferenceResult infer(const std::vector<std::string>& initial_facts,
                                        const std::vector<HornRule>& rules,
                                        std::size_t max_derived_facts = 10000,
                                        std::size_t max_rounds = 10000) const;
};

} // namespace rb
