#include "vault/knowledge_codec.hpp"

#include <algorithm>
#include <set>
#include <string_view>
#include <utility>

namespace rb {
namespace {

constexpr std::string_view kFactPrefix = "RBFACT1";
constexpr std::string_view kRulePrefix = "RBRULE1";
constexpr std::size_t kMaxAtomBytes = 128;
constexpr std::size_t kMaxRulePremises = 32;

void set_error(std::string* error, std::uint64_t block_index, const std::string& detail) {
    if (error) *error = "block " + std::to_string(block_index) + ": " + detail;
}

bool is_atom(std::string_view atom) {
    if (atom.empty() || atom.size() > kMaxAtomBytes) return false;
    for (const unsigned char byte : atom) {
        const bool alpha = (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z');
        const bool digit = byte >= '0' && byte <= '9';
        if (!alpha && !digit && byte != ':' && byte != '_' && byte != '-' && byte != '.') return false;
    }
    return true;
}

bool modality_is(const VaultBlock& block, ModalityType expected) {
    return block.meta.modality == expected;
}

} // namespace

bool is_valid_proposition_id(std::string_view proposition) noexcept {
    return is_atom(proposition);
}

std::optional<KnowledgeBase> decode_knowledge_vault(const MerkleVault& vault, std::string* error) {
    if (error) error->clear();
    if (!vault.verify()) {
        if (error) *error = "vault integrity verification failed";
        return std::nullopt;
    }

    KnowledgeBase result;
    for (const auto& block : vault.blocks()) {
        if (block.payload.empty()) {
            ++result.ignored_block_count;
            continue;
        }
        const std::string_view payload(reinterpret_cast<const char*>(block.payload.data()), block.payload.size());
        const bool fact_record = payload.starts_with(kFactPrefix);
        const bool rule_record = payload.starts_with(kRulePrefix);
        if (!fact_record && !rule_record) {
            ++result.ignored_block_count;
            continue;
        }

        if (fact_record) {
            if (!modality_is(block, ModalityType::TextAxiom)) {
                set_error(error, block.meta.block_index, "RBFACT1 record requires text modality");
                return std::nullopt;
            }
            if (!payload.starts_with("RBFACT1\t")) {
                set_error(error, block.meta.block_index, "malformed RBFACT1 record header");
                return std::nullopt;
            }
            const auto proposition = payload.substr(kFactPrefix.size() + 1);
            if (!is_atom(proposition)) {
                set_error(error, block.meta.block_index, "invalid proposition identifier");
                return std::nullopt;
            }
            result.facts.push_back(SourcedFact{std::string(proposition), block.meta.block_index});
            continue;
        }

        if (!modality_is(block, ModalityType::CodeSynthesis)) {
            set_error(error, block.meta.block_index, "RBRULE1 record requires code modality");
            return std::nullopt;
        }
        if (!payload.starts_with("RBRULE1\t")) {
            set_error(error, block.meta.block_index, "malformed RBRULE1 record header");
            return std::nullopt;
        }
        const auto body = payload.substr(kRulePrefix.size() + 1);
        const auto first_tab = body.find('\t');
        if (first_tab == std::string_view::npos || body.find('\t', first_tab + 1) != std::string_view::npos) {
            set_error(error, block.meta.block_index, "rule record must have premises and one conclusion field");
            return std::nullopt;
        }
        const auto premise_field = body.substr(0, first_tab);
        const auto conclusion = body.substr(first_tab + 1);
        if (!is_atom(conclusion)) {
            set_error(error, block.meta.block_index, "invalid rule conclusion identifier");
            return std::nullopt;
        }

        std::vector<std::string> premises;
        std::set<std::string> unique_premises;
        std::size_t start = 0;
        while (start <= premise_field.size()) {
            const auto comma = premise_field.find(',', start);
            const auto end = comma == std::string_view::npos ? premise_field.size() : comma;
            const auto premise = premise_field.substr(start, end - start);
            if (!is_atom(premise)) {
                set_error(error, block.meta.block_index, "invalid rule premise identifier");
                return std::nullopt;
            }
            std::string owned(premise);
            if (!unique_premises.insert(owned).second) {
                set_error(error, block.meta.block_index, "duplicate rule premise");
                return std::nullopt;
            }
            premises.push_back(std::move(owned));
            if (premises.size() > kMaxRulePremises) {
                set_error(error, block.meta.block_index, "rule exceeds 32 premises");
                return std::nullopt;
            }
            if (comma == std::string_view::npos) break;
            start = comma + 1;
        }
        result.rules.push_back(SourcedRule{HornRule{std::move(premises), std::string(conclusion)},
                                           block.meta.block_index});
    }
    return result;
}

} // namespace rb
