#include "core/planner.hpp"

#include <utility>

namespace rb {

Planner::Planner(const KnowledgeBase& knowledge) : index_(knowledge) {
    for (const auto& fact : knowledge.facts) facts_.insert(fact.proposition);
    for (const auto& rule : knowledge.rules) {
        rules_by_block_[rule.source_block_index] = rule;
        bool has_variable = atom_has_variable(rule.rule.conclusion);
        for (const auto& premise : rule.rule.premises) has_variable = has_variable || atom_has_variable(premise);
        if (has_variable) variable_rules_.push_back(rule);
    }
}

bool Planner::solve_premises(const std::vector<std::string>& premises, std::size_t index,
                             Substitution& substitution, std::set<std::string>& visiting,
                             std::set<std::string>& failed, std::vector<PlanStep>& steps) const {
    if (index == premises.size()) return true;
    const std::string instantiated = substitute_atom(premises[index], substitution);
    if (!atom_has_variable(instantiated)) {
        if (!satisfy(instantiated, visiting, failed, steps)) return false;
        return solve_premises(premises, index + 1, substitution, visiting, failed, steps);
    }
    for (const auto& fact : facts_) {
        Substitution trial = substitution;
        if (!unify_atom(instantiated, fact, trial)) continue;
        const std::size_t saved = steps.size();
        if (satisfy(fact, visiting, failed, steps) &&
            solve_premises(premises, index + 1, trial, visiting, failed, steps)) {
            substitution = trial;
            return true;
        }
        steps.resize(saved);
    }
    return false;
}

bool Planner::satisfy(const std::string& goal, std::set<std::string>& visiting, std::set<std::string>& failed,
                      std::vector<PlanStep>& steps) const {
    if (facts_.contains(goal)) return true;
    if (failed.contains(goal) || visiting.contains(goal)) return false;

    std::vector<const SourcedRule*> candidates;
    const auto matches = index_.search(goal, index_.fact_count() + index_.rule_count());
    for (const auto& match : matches) {
        if (!match.is_rule || match.atom != goal) continue;
        const auto it = rules_by_block_.find(match.block_index);
        if (it != rules_by_block_.end()) candidates.push_back(&it->second);
    }
    for (const auto& rule : variable_rules_) candidates.push_back(&rule);

    visiting.insert(goal);
    for (const SourcedRule* rule : candidates) {
        Substitution substitution;
        if (!unify_atom(rule->rule.conclusion, goal, substitution)) continue;
        std::vector<PlanStep> trial_steps;
        if (!solve_premises(rule->rule.premises, 0, substitution, visiting, failed, trial_steps)) continue;

        PlanStep step;
        step.rule_block_index = rule->source_block_index;
        step.conclusion = goal;
        for (const auto& premise : rule->rule.premises) {
            step.premises.push_back(substitute_atom(premise, substitution));
        }
        steps.insert(steps.end(), trial_steps.begin(), trial_steps.end());
        steps.push_back(std::move(step));
        visiting.erase(goal);
        return true;
    }
    visiting.erase(goal);
    failed.insert(goal);
    return false;
}

PlanResult Planner::plan(const std::string& goal) const {
    PlanResult result;
    if (atom_has_variable(goal)) {
        result.missing.push_back(goal);
        return result;
    }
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
