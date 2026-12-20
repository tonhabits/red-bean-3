#pragma once

#include "vault/merkle_vault.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace rb {

// Reads and validates one complete cartridge. The current implementation keeps
// the serialized cartridge in memory and rejects files larger than 1 GiB.
[[nodiscard]] std::optional<MerkleVault> load_vault_file(const std::filesystem::path& path,
                                                         std::string* error = nullptr);

// Serializes to a sibling temporary file and flushes it before atomically
// installing it. When replace_existing is false, an existing path is preserved.
[[nodiscard]] bool save_vault_file_atomic(const MerkleVault& vault,
                                          const std::filesystem::path& path,
                                          std::string* error = nullptr,
                                          bool replace_existing = true);

} // namespace rb
