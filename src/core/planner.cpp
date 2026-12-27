#include "core/planner.hpp"

namespace rb {

Planner::Planner(const KnowledgeBase& knowledge) : index_(knowledge) {
    for (const auto& fact : knowledge.facts) facts_.insert(fact.proposition);
    for (const auto& rule : knowledge.rules) rules_by_block_[rule.source_block_index] = rule;
}

bool Planner::satisfy(const std::string& atom, std::set<std::string>& visiting, std::set<std::string>& failed,
                      std::vector<PlanStep>& steps) const {
    if (facts_.contains(atom)) return true;
    if (failed.contains(atom)) return false;
    if (visiting.contains(atom)) return false;

    const auto matches = index_.search(atom, index_.fact_count() + index_.rule_count());
    std::vector<const SourcedRule*> rules;
    for (const auto& match : matches) {
        if (!match.is_rule || match.atom != atom) continue;
        const auto it = rules_by_block_.find(match.block_index);
        if (it != rules_by_block_.end()) rules.push_back(&it->second);
    }
    if (rules.empty()) {
        failed.insert(atom);
        return false;
    }

    visiting.insert(atom);
    for (const auto* rule : rules) {
        std::size_t trial_steps = steps.size();
        bool ok = true;
        for (const auto& premise : rule->rule.premises) {
            if (!satisfy(premise, visiting, failed, steps)) {
                ok = false;
                break;
            }
        }
        if (ok) {
            PlanStep step;
            step.rule_block_index = rule->source_block_index;
            step.conclusion = rule->rule.conclusion;
            step.premises = rule->rule.premises;
            steps.push_back(std::move(step));
            visiting.erase(atom);
            return true;
        }
        steps.resize(trial_steps);
    }
    visiting.erase(atom);
    failed.insert(atom);
    return false;
}

PlanResult Planner::plan(const std::string& goal) const {
    PlanResult result;
    std::set<std::string> visiting;
    std::set<std::string> failed;
    result.success = satisfy(goal, visiting, failed, result.steps);
    if (!result.success) {
        result.steps.clear();
        result.missing.assign(failed.begin(), failed.end());
    }
    return result;
}

} // namespace rb
