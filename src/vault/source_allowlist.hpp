#pragma once

#include "core/sha256.hpp"

#include <filesystem>
#include <optional>
#include <set>
#include <string>

namespace rb {

using SourceAllowlist = std::set<Sha256Digest>;

// Loads the strict RBAL1 text allowlist. Entries are exact payload SHA-256
// digests, not signatures or proof that the claims are true.
[[nodiscard]] std::optional<SourceAllowlist> load_source_allowlist(const std::filesystem::path& path,
                                                                    std::string* error = nullptr);

[[nodiscard]] bool is_source_allowlisted(const SourceAllowlist& allowlist,
                                         const Sha256Digest& payload_hash);

} // namespace rb
