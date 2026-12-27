#pragma once

#include "core/retrieval_index.hpp"
#include "core/unify.hpp"
#include "vault/knowledge_codec.hpp"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace rb {

struct PlanStep {
    std::uint64_t rule_block_index = 0;
    std::string conclusion;
    std::vector<std::string> premises;
};

struct PlanResult {
    bool success = false;
    std::vector<PlanStep> steps;
    std::vector<std::string> missing;
};

// Deterministic backward-chaining planner over facts and Horn rules (ground or with ?variables).
// Returns a rule application order that derives a ground goal from known facts,
// or the unmet leaf propositions when no plan exists. No search heuristics, no truth claims.
class Planner {
  public:
    explicit Planner(const KnowledgeBase& knowledge);

    [[nodiscard]] PlanResult plan(const std::string& goal) const;

  private:
    bool satisfy(const std::string& goal, std::set<std::string>& visiting, std::set<std::string>& failed,
                 std::vector<PlanStep>& steps) const;

    bool solve_premises(const std::vector<std::string>& premises, std::size_t index,
                        Substitution& substitution, std::set<std::string>& visiting,
                        std::set<std::string>& failed, std::vector<PlanStep>& steps) const;

    std::set<std::string> facts_;
    std::map<std::uint64_t, SourcedRule> rules_by_block_;
    std::vector<SourcedRule> variable_rules_;
    RetrievalIndex index_;
};

} // namespace rb
