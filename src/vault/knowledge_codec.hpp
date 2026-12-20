#pragma once

#include "core/grounded_reasoner.hpp"
#include "vault/merkle_vault.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace rb {

struct KnowledgeBase {
    std::vector<SourcedFact> facts;
    std::vector<SourcedRule> rules;
    std::size_t ignored_block_count = 0;
};

[[nodiscard]] bool is_valid_proposition_id(std::string_view proposition) noexcept;

// Decodes only the explicit Red Bean records documented in docs/knowledge-format.md.
// Opaque non-record blocks are ignored; malformed reserved records reject the input.
[[nodiscard]] std::optional<KnowledgeBase> decode_knowledge_vault(const MerkleVault& vault,
                                                                  std::string* error = nullptr);

} // namespace rb
