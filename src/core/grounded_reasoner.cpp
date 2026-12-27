#include "core/grounded_reasoner.hpp"

#include <map>
#include <set>
#include <stdexcept>

namespace rb {

GroundedInferenceResult GroundedReasoner::infer(const std::vector<SourcedFact>& facts,
                                                const std::vector<SourcedRule>& sourced_rules,
                                                std::size_t max_derived_facts,
                                                std::size_t max_rounds) const {
    std::vector<std::string> propositions;
    propositions.reserve(facts.size());
    std::vector<HornRule> rules;
    rules.reserve(sourced_rules.size());
    std::map<std::string, std::set<std::uint64_t>> support_by_proposition;

    for (const auto& fact : facts) {
        if (fact.proposition.empty()) throw std::invalid_argument("sourced propositions must not be empty");
        propositions.push_back(fact.proposition);
        support_by_proposition[fact.proposition].insert(fact.source_block_index);
    }
    for (const auto& sourced_rule : sourced_rules) rules.push_back(sourced_rule.rule);

    const LogicEngine engine;
    GroundedInferenceResult result;
    result.inference = engine.infer(propositions, rules, max_derived_facts, max_rounds);

    for (const auto& derivation : result.inference.derivations) {
        if (derivation.rule_index >= sourced_rules.size()) {
            throw std::logic_error("inference returned an invalid rule index");
        }
        std::set<std::uint64_t> supports;
        supports.insert(sourced_rules[derivation.rule_index].source_block_index);
        for (const auto& premise : derivation.premises) {
            if (!premise.empty() && premise.front() == '!') continue;
            const auto found = support_by_proposition.find(premise);
            if (found == support_by_proposition.end()) {
                throw std::logic_error("inference derivation refers to an unsupported premise");
            }
            supports.insert(found->second.begin(), found->second.end());
        }
        support_by_proposition[derivation.conclusion].insert(supports.begin(), supports.end());
    }

    result.provenance.reserve(result.inference.known_facts.size());
    for (const auto& proposition : result.inference.known_facts) {
        const auto found = support_by_proposition.find(proposition);
        if (found == support_by_proposition.end()) {
            throw std::logic_error("inferred proposition has no provenance");
        }
        result.provenance.push_back(FactProvenance{
            proposition,
            std::vector<std::uint64_t>(found->second.begin(), found->second.end()),
        });
    }
    return result;
}

} // namespace rb
