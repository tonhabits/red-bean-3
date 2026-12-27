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

struct FactIndex {
    std::vector<std::string> all;
    std::map<std::string, std::vector<std::string>> by_predicate;
    std::map<std::string, std::map<std::size_t, std::map<std::string, std::vector<std::string>>>> by_argument;

    void add(const std::string& fact) {
        all.push_back(fact);
        by_predicate[predicate_of(fact)].push_back(fact);
        const auto tokens = split_atom(fact);
        if (tokens.empty()) return;
        for (std::size_t pos = 1; pos < tokens.size(); ++pos) {
            by_argument[tokens[0]][pos][tokens[pos]].push_back(fact);
        }
    }
};

void semi_match(const std::vector<std::string>& premises, std::size_t index, std::size_t join_index,
                const FactIndex& known, const FactIndex& delta, Substitution& substitution,
                std::vector<Substitution>& solutions, std::size_t cap) {
    if (solutions.size() >= cap) return;
    if (index == premises.size()) {
        solutions.push_back(substitution);
        return;
    }
    const FactIndex& source = index == join_index ? delta : known;
    const std::string predicate = predicate_of(premises[index]);
    const auto extend = [&](const std::string& fact) -> bool {
        Substitution trial = substitution;
        if (!unify_atom(premises[index], fact, trial)) return false;
        semi_match(premises, index + 1, join_index, known, delta, trial, solutions, cap);
        return solutions.size() >= cap;
    };
    if (is_variable_token(predicate)) {
        for (const auto& fact : source.all) {
            if (extend(fact)) return;
        }
        return;
    }
    const auto pattern_tokens = split_atom(premises[index]);
    for (std::size_t pos = 1; pos < pattern_tokens.size(); ++pos) {
        std::string value;
        if (is_variable_token(pattern_tokens[pos])) {
            const auto bound = substitution.find(pattern_tokens[pos]);
            if (bound == substitution.end()) continue;
            value = bound->second;
        } else {
            value = pattern_tokens[pos];
        }
        const auto pred_it = source.by_argument.find(predicate);
        if (pred_it == source.by_argument.end()) return;
        const auto pos_it = pred_it->second.find(pos);
        if (pos_it == pred_it->second.end()) return;
        const auto value_it = pos_it->second.find(value);
        if (value_it == pos_it->second.end()) return;
        for (const auto& fact : value_it->second) {
            if (extend(fact)) return;
        }
        return;
    }
    const auto bucket = source.by_predicate.find(predicate);
    if (bucket == source.by_predicate.end()) return;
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
    FactIndex known_index;
    for (const auto& fact : known) known_index.add(fact);
    FactIndex delta_index = known_index;

    std::size_t round = 0;
    while (round < max_rounds) {
        ++round;
        std::vector<std::string> produced;
        std::set<std::string> produced_set;

        for (std::size_t index = 0; index < rules.size(); ++index) {
            const auto& rule = rules[index];
            bool has_negation = false;
            for (const auto& premise : rule.premises) has_negation = has_negation || premise.starts_with('!');
            if (has_negation) {
                std::vector<std::string> positives;
                std::vector<std::string> negatives;
                for (const auto& premise : rule.premises) {
                    if (premise.starts_with('!')) negatives.push_back(premise.substr(1));
                    else positives.push_back(premise);
                }
                std::vector<Substitution> solutions;
                Substitution start;
                if (positives.empty()) solutions.push_back(start);
                else semi_match(positives, 0, positives.size(), known_index, known_index, start, solutions,
                                max_derived_facts + 1);
                for (const auto& substitution : solutions) {
                    bool blocked = false;
                    for (const auto& negative : negatives) {
                        const std::string atom = substitute_atom(negative, substitution);
                        if (blocked) break;
                        if (atom_has_variable(atom) || known.find(atom) != known.end()) blocked = true;
                    }
                    if (blocked) continue;
                    const std::string conclusion = substitute_atom(rule.conclusion, substitution);
                    if (atom_has_variable(conclusion) || known.find(conclusion) != known.end() ||
                        produced_set.find(conclusion) != produced_set.end()) continue;
                    if (result.derivations.size() == max_derived_facts) {
                        result.limit_reached = true;
                        for (const auto& fact : produced) known.insert(fact);
                        result.known_facts.assign(known.begin(), known.end());
                        return result;
                    }
                    std::vector<std::string> instantiated;
                    instantiated.reserve(rule.premises.size());
                    for (const auto& premise : rule.premises) {
                        if (premise.starts_with('!')) instantiated.push_back("!" + substitute_atom(premise.substr(1), substitution));
                        else instantiated.push_back(substitute_atom(premise, substitution));
                    }
                    result.derivations.push_back(Derivation{index, round, std::move(instantiated), conclusion});
                    produced.push_back(conclusion);
                    produced_set.insert(conclusion);
                }
                continue;
            }
            if (!rule_has_variables(rule)) {
                if (known.find(rule.conclusion) != known.end() || !rule_enabled(rule, known)) continue;
                if (result.derivations.size() == max_derived_facts) {
                    result.limit_reached = true;
                    result.known_facts.assign(known.begin(), known.end());
                    return result;
                }
                known.insert(rule.conclusion);
                known_index.add(rule.conclusion);
                produced.push_back(rule.conclusion);
                produced_set.insert(rule.conclusion);
                result.derivations.push_back(Derivation{index, round, rule.premises, rule.conclusion});
                continue;
            }

            for (std::size_t join = 0; join < rule.premises.size(); ++join) {
                std::vector<Substitution> solutions;
                Substitution start;
                semi_match(rule.premises, 0, join, known_index, delta_index, start, solutions,
                           max_derived_facts + 1);
                for (const auto& substitution : solutions) {
                    const std::string conclusion = substitute_atom(rule.conclusion, substitution);
                    if (atom_has_variable(conclusion) || known.find(conclusion) != known.end() ||
                        produced_set.find(conclusion) != produced_set.end()) continue;
                    if (result.derivations.size() == max_derived_facts) {
                        result.limit_reached = true;
                        for (const auto& fact : produced) known.insert(fact);
                        result.known_facts.assign(known.begin(), known.end());
                        return result;
                    }
                    std::vector<std::string> instantiated;
                    instantiated.reserve(rule.premises.size());
                    for (const auto& premise : rule.premises) {
                        instantiated.push_back(substitute_atom(premise, substitution));
                    }
                    result.derivations.push_back(Derivation{index, round, std::move(instantiated), conclusion});
                    produced.push_back(conclusion);
                    produced_set.insert(conclusion);
                }
            }
        }

        if (produced.empty()) {
            result.known_facts.assign(known.begin(), known.end());
            return result;
        }
        delta_index = FactIndex{};
        for (const auto& fact : produced) {
            known_index.add(fact);
            delta_index.add(fact);
        }
        known.insert(produced.begin(), produced.end());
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
