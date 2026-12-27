#include "core/logic_engine.hpp"

#include "core/unify.hpp"

#include <map>
#include <set>
#include <stdexcept>

namespace rb {
namespace {

void validate_atom(const std::string& atom) {
    if (atom.empty()) throw std::invalid_argument("propositions must not be empty");
}

bool rule_enabled(const HornRule& rule, const std::set<std::string>& known) {
    for (const auto& premise : rule.premises) {
        if (known.find(premise) == known.end()) return false;
    }
    return true;
}

bool rule_has_variables(const HornRule& rule) {
    if (atom_has_variable(rule.conclusion)) return true;
    for (const auto& premise : rule.premises) {
        if (atom_has_variable(premise)) return true;
    }
    return false;
}

std::string predicate_of(const std::string& atom) {
    const auto colon = atom.find(':');
    return colon == std::string::npos ? atom : atom.substr(0, colon);
}

void match_premises(const std::vector<std::string>& premises, std::size_t index,
                    const std::map<std::string, std::vector<std::string>>& by_predicate,
                    const std::vector<std::string>& all_known, Substitution& substitution,
                    std::vector<Substitution>& solutions, std::size_t cap) {
    if (solutions.size() >= cap) return;
    if (index == premises.size()) {
        solutions.push_back(substitution);
        return;
    }
    const std::string predicate = predicate_of(premises[index]);
    const auto extend = [&](const std::string& fact) -> bool {
        Substitution trial = substitution;
        if (!unify_atom(premises[index], fact, trial)) return false;
        match_premises(premises, index + 1, by_predicate, all_known, trial, solutions, cap);
        return solutions.size() >= cap;
    };
    if (is_variable_token(predicate)) {
        for (const auto& fact : all_known) {
            if (extend(fact)) return;
        }
        return;
    }
    const auto bucket = by_predicate.find(predicate);
    if (bucket == by_predicate.end()) return;
    for (const auto& fact : bucket->second) {
        if (extend(fact)) return;
    }
}

} // namespace

InferenceResult LogicEngine::infer(const std::vector<std::string>& initial_facts,
                                   const std::vector<HornRule>& rules,
                                   std::size_t max_derived_facts,
                                   std::size_t max_rounds) const {
    std::set<std::string> known;
    for (const auto& fact : initial_facts) {
        validate_atom(fact);
        known.insert(fact);
    }
    for (const auto& rule : rules) {
        validate_atom(rule.conclusion);
        if (rule.premises.empty()) throw std::invalid_argument("Horn rules require at least one premise");
        for (const auto& premise : rule.premises) validate_atom(premise);
    }

    InferenceResult result;
    std::size_t round = 0;
    while (round < max_rounds) {
        ++round;
        bool changed = false;
        for (std::size_t index = 0; index < rules.size(); ++index) {
            const auto& rule = rules[index];
            if (!rule_has_variables(rule)) {
                if (known.find(rule.conclusion) != known.end() || !rule_enabled(rule, known)) continue;
                if (result.derivations.size() == max_derived_facts) {
                    result.limit_reached = true;
                    result.known_facts.assign(known.begin(), known.end());
                    return result;
                }
                known.insert(rule.conclusion);
                result.derivations.push_back(Derivation{index, round, rule.premises, rule.conclusion});
                changed = true;
                continue;
            }

            const std::vector<std::string> known_vector(known.begin(), known.end());
            std::map<std::string, std::vector<std::string>> by_predicate;
            for (const auto& fact : known_vector) by_predicate[predicate_of(fact)].push_back(fact);
            std::vector<Substitution> solutions;
            Substitution start;
            match_premises(rule.premises, 0, by_predicate, known_vector, start, solutions, max_derived_facts + 1);
            for (const auto& substitution : solutions) {
                const std::string conclusion = substitute_atom(rule.conclusion, substitution);
                if (atom_has_variable(conclusion) || known.find(conclusion) != known.end()) continue;
                if (result.derivations.size() == max_derived_facts) {
                    result.limit_reached = true;
                    result.known_facts.assign(known.begin(), known.end());
                    return result;
                }
                std::vector<std::string> instantiated;
                instantiated.reserve(rule.premises.size());
                for (const auto& premise : rule.premises) {
                    instantiated.push_back(substitute_atom(premise, substitution));
                }
                known.insert(conclusion);
                result.derivations.push_back(Derivation{index, round, std::move(instantiated), conclusion});
                changed = true;
            }
        }
        if (!changed) {
            result.known_facts.assign(known.begin(), known.end());
            return result;
        }
    }

    for (const auto& rule : rules) {
        if (!rule_has_variables(rule) && known.find(rule.conclusion) == known.end() &&
            rule_enabled(rule, known)) {
            result.limit_reached = true;
            break;
        }
    }
    result.known_facts.assign(known.begin(), known.end());
    return result;
}

} // namespace rb
