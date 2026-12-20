#pragma once

#include "core/sha256.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace rb {

enum class ModalityType : std::uint8_t {
    TextAxiom = 1,
    CodeSynthesis = 2,
    CadGeometry3D = 3,
    AudioSpectral = 4,
    VisionStruct = 5,
    AgenticWorkflow = 6,
    NativeToolBinary = 7,
};

struct VaultHeader {
    std::uint32_t format_version = 1;
    std::uint32_t flags = 0;
    std::uint64_t genesis_timestamp = 0;
    std::uint64_t total_blocks = 0;
    Sha256Digest genesis_hash{};
};

struct BlockMeta {
    std::uint64_t block_index = 0;
    ModalityType modality = ModalityType::TextAxiom;
    std::uint16_t confidence_score = 0;
    std::uint64_t payload_size = 0;
    Sha256Digest prev_block_hash{};
    Sha256Digest payload_hash{};
};

struct VaultBlock {
    BlockMeta meta;
    std::vector<std::uint8_t> payload;
    std::uint64_t payload_crc64 = 0;
    Sha256Digest block_hash{};
};

struct VaultMatch {
    std::uint64_t block_index = 0;
    std::size_t byte_offset = 0;
};

struct VaultSearchResult {
    std::vector<VaultMatch> matches;
    bool truncated = false;
};

// A deterministic append-only cartridge. The hash chain detects accidental or
// uncoordinated edits; it is not an authenticity signature without a trusted tip.
class MerkleVault {
  public:
    MerkleVault();

    void append(ModalityType modality, std::uint16_t confidence_score,
                const std::vector<std::uint8_t>& payload);

    [[nodiscard]] bool verify() const;
    // Case-sensitive exact search in O(payload bytes + needle bytes) using KMP.
    // Empty needles return no matches; results are capped to avoid unbounded memory.
    [[nodiscard]] VaultSearchResult find_exact(const std::vector<std::uint8_t>& needle,
                                               std::size_t max_matches = 100000) const;
    [[nodiscard]] std::vector<std::uint8_t> serialize() const;
    [[nodiscard]] static std::optional<MerkleVault> deserialize(const std::vector<std::uint8_t>& bytes);

    [[nodiscard]] std::size_t block_count() const noexcept { return blocks_.size(); }
    [[nodiscard]] const VaultHeader& header() const noexcept { return header_; }
    [[nodiscard]] const std::vector<VaultBlock>& blocks() const noexcept { return blocks_; }
    [[nodiscard]] const Sha256Digest& tip_hash() const noexcept;

  private:
    VaultHeader header_;
    std::vector<VaultBlock> blocks_;
};

} // namespace rb
