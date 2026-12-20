#include "core/logic_engine.hpp"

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
            if (known.find(rule.conclusion) != known.end() || !rule_enabled(rule, known)) continue;
            if (result.derivations.size() == max_derived_facts) {
                result.limit_reached = true;
                result.known_facts.assign(known.begin(), known.end());
                return result;
            }
            known.insert(rule.conclusion);
            result.derivations.push_back(Derivation{index, round, rule.premises, rule.conclusion});
            changed = true;
        }
        if (!changed) {
            result.known_facts.assign(known.begin(), known.end());
            return result;
        }
    }

    for (const auto& rule : rules) {
        if (known.find(rule.conclusion) == known.end() && rule_enabled(rule, known)) {
            result.limit_reached = true;
            break;
        }
    }
    result.known_facts.assign(known.begin(), known.end());
    return result;
}

} // namespace rb
