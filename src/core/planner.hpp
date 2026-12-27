#pragma once

#include "core/retrieval_index.hpp"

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

// Deterministic backward-chaining planner over explicit facts and Horn rules.
// It returns a rule application order that derives the goal from known facts,
// or the unmet leaf propositions when no plan exists. No search heuristics, no truth claims.
class Planner {
  public:
    explicit Planner(const KnowledgeBase& knowledge);

    [[nodiscard]] PlanResult plan(const std::string& goal) const;

  private:
    bool satisfy(const std::string& atom, std::set<std::string>& visiting, std::set<std::string>& failed,
                 std::vector<PlanStep>& steps) const;

    std::set<std::string> facts_;
    std::map<std::uint64_t, SourcedRule> rules_by_block_;
    RetrievalIndex index_;
};

} // namespace rb
