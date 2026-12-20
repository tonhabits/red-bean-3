#include "vault/merkle_vault.hpp"

#include "core/crc64.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <utility>

namespace rb {
namespace {

constexpr std::array<std::uint8_t, 8> kMagic{'R', 'B', 'N', '3', 'C', 'O', 'R', 'E'};
constexpr std::array<std::uint8_t, 8> kEndBlock{'E', 'N', 'D', 'B', 'L', 'O', 'C', 'K'};
constexpr std::uint32_t kFormatVersion = 1;
constexpr std::size_t kHeaderSize = 64;
constexpr std::size_t kBlockMetadataSize = 84;
constexpr std::size_t kBlockTrailerSize = 48; // CRC64 + block SHA-256 + end marker.
constexpr std::array<std::uint8_t, 21> kGenesisLabel{
    'R', 'B', 'N', '3', ' ', 'g', 'e', 'n', 'e', 's', 'i', 's', ' ', 'v', '1', '\0', '\0', '\0', '\0', '\0', '\0'};

void append_u16(std::vector<std::uint8_t>& out, std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v));
    out.push_back(static_cast<std::uint8_t>(v >> 8));
}
void append_u32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    for (unsigned i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}
void append_u64(std::vector<std::uint8_t>& out, std::uint64_t v) {
    for (unsigned i = 0; i < 8; ++i) out.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
}

bool read_u16(const std::vector<std::uint8_t>& in, std::size_t& pos, std::uint16_t& v) {
    if (in.size() - pos < 2) return false;
    v = static_cast<std::uint16_t>(in[pos]) | static_cast<std::uint16_t>(in[pos + 1] << 8);
    pos += 2;
    return true;
}
bool read_u32(const std::vector<std::uint8_t>& in, std::size_t& pos, std::uint32_t& v) {
    if (in.size() - pos < 4) return false;
    v = 0;
    for (unsigned i = 0; i < 4; ++i) v |= static_cast<std::uint32_t>(in[pos + i]) << (8 * i);
    pos += 4;
    return true;
}
bool read_u64(const std::vector<std::uint8_t>& in, std::size_t& pos, std::uint64_t& v) {
    if (in.size() - pos < 8) return false;
    v = 0;
    for (unsigned i = 0; i < 8; ++i) v |= static_cast<std::uint64_t>(in[pos + i]) << (8 * i);
    pos += 8;
    return true;
}

Sha256Digest genesis_hash() {
    return sha256(kGenesisLabel.data(), kGenesisLabel.size());
}

std::vector<std::uint8_t> encode_metadata(const BlockMeta& meta) {
    std::vector<std::uint8_t> out;
    out.reserve(kBlockMetadataSize);
    append_u64(out, meta.block_index);
    out.push_back(static_cast<std::uint8_t>(meta.modality));
    append_u16(out, meta.confidence_score);
    out.push_back(0); // Reserved; must remain zero for version 1.
    append_u64(out, meta.payload_size);
    out.insert(out.end(), meta.prev_block_hash.begin(), meta.prev_block_hash.end());
    out.insert(out.end(), meta.payload_hash.begin(), meta.payload_hash.end());
    return out;
}

Sha256Digest hash_block(const std::vector<std::uint8_t>& metadata,
                        const std::vector<std::uint8_t>& payload, std::uint64_t crc) {
    Sha256 h;
    h.update(metadata.data(), metadata.size());
    if (!payload.empty()) h.update(payload.data(), payload.size());
    std::array<std::uint8_t, 8> crc_bytes{};
    for (unsigned i = 0; i < crc_bytes.size(); ++i) crc_bytes[i] = static_cast<std::uint8_t>(crc >> (8 * i));
    h.update(crc_bytes.data(), crc_bytes.size());
    return h.final();
}

bool valid_modality(std::uint8_t value) {
    return value >= static_cast<std::uint8_t>(ModalityType::TextAxiom) &&
           value <= static_cast<std::uint8_t>(ModalityType::NativeToolBinary);
}

} // namespace

MerkleVault::MerkleVault() {
    header_.format_version = kFormatVersion;
    header_.genesis_hash = genesis_hash();
}

void MerkleVault::append(ModalityType modality, std::uint16_t confidence_score,
                         const std::vector<std::uint8_t>& payload) {
    if (!valid_modality(static_cast<std::uint8_t>(modality))) {
        throw std::invalid_argument("unsupported vault modality");
    }
    if (blocks_.size() >= std::numeric_limits<std::uint64_t>::max()) {
        throw std::length_error("vault block index limit reached");
    }

    VaultBlock block;
    block.meta.block_index = static_cast<std::uint64_t>(blocks_.size());
    block.meta.modality = modality;
    block.meta.confidence_score = confidence_score;
    block.meta.payload_size = static_cast<std::uint64_t>(payload.size());
    block.meta.prev_block_hash = blocks_.empty() ? header_.genesis_hash : blocks_.back().block_hash;
    block.payload = payload;
    block.meta.payload_hash = sha256(block.payload.data(), block.payload.size());
    block.payload_crc64 = crc64_fast(block.payload.data(), block.payload.size());
    block.block_hash = hash_block(encode_metadata(block.meta), block.payload, block.payload_crc64);
    blocks_.push_back(std::move(block));
    header_.total_blocks = static_cast<std::uint64_t>(blocks_.size());
}

bool MerkleVault::verify() const {
    if (header_.format_version != kFormatVersion || header_.flags != 0 || header_.genesis_timestamp != 0 ||
        header_.genesis_hash != genesis_hash() || header_.total_blocks != blocks_.size()) return false;

    Sha256Digest expected_previous = header_.genesis_hash;
    for (std::size_t i = 0; i < blocks_.size(); ++i) {
        const auto& block = blocks_[i];
        if (block.meta.block_index != i || block.meta.prev_block_hash != expected_previous ||
            block.meta.payload_size != block.payload.size() ||
            !valid_modality(static_cast<std::uint8_t>(block.meta.modality))) return false;
        const auto payload_hash = sha256(block.payload.data(), block.payload.size());
        const auto payload_crc = crc64_fast(block.payload.data(), block.payload.size());
        if (payload_hash != block.meta.payload_hash || payload_crc != block.payload_crc64) return false;
        const auto digest = hash_block(encode_metadata(block.meta), block.payload, block.payload_crc64);
        if (digest != block.block_hash) return false;
        expected_previous = digest;
    }
    return true;
}

VaultSearchResult MerkleVault::find_exact(const std::vector<std::uint8_t>& needle,
                                           std::size_t max_matches) const {
    VaultSearchResult result;
    if (needle.empty()) return result;

    std::vector<std::size_t> prefix(needle.size(), 0);
    for (std::size_t i = 1, matched = 0; i < needle.size(); ++i) {
        while (matched > 0 && needle[i] != needle[matched]) matched = prefix[matched - 1];
        if (needle[i] == needle[matched]) ++matched;
        prefix[i] = matched;
    }

    for (const auto& block : blocks_) {
        std::size_t matched = 0;
        for (std::size_t i = 0; i < block.payload.size(); ++i) {
            while (matched > 0 && block.payload[i] != needle[matched]) matched = prefix[matched - 1];
            if (block.payload[i] == needle[matched]) ++matched;
            if (matched == needle.size()) {
                if (result.matches.size() == max_matches) {
                    result.truncated = true;
                    return result;
                }
                result.matches.push_back(VaultMatch{block.meta.block_index, i + 1 - needle.size()});
                matched = prefix[matched - 1]; // Preserve overlap matches.
            }
        }
    }
    return result;
}

std::vector<std::uint8_t> MerkleVault::serialize() const {
    std::vector<std::uint8_t> out;
    if (!verify()) return out;
    out.reserve(kHeaderSize);
    out.insert(out.end(), kMagic.begin(), kMagic.end());
    append_u32(out, header_.format_version);
    append_u32(out, header_.flags);
    append_u64(out, header_.genesis_timestamp);
    append_u64(out, header_.total_blocks);
    out.insert(out.end(), header_.genesis_hash.begin(), header_.genesis_hash.end());

    for (const auto& block : blocks_) {
        const auto metadata = encode_metadata(block.meta);
        out.insert(out.end(), metadata.begin(), metadata.end());
        out.insert(out.end(), block.payload.begin(), block.payload.end());
        append_u64(out, block.payload_crc64);
        out.insert(out.end(), block.block_hash.begin(), block.block_hash.end());
        out.insert(out.end(), kEndBlock.begin(), kEndBlock.end());
    }
    return out;
}

std::optional<MerkleVault> MerkleVault::deserialize(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() < kHeaderSize || !std::equal(kMagic.begin(), kMagic.end(), bytes.begin())) return std::nullopt;
    std::size_t pos = kMagic.size();
    MerkleVault vault;
    std::uint32_t version = 0;
    std::uint64_t count = 0;
    if (!read_u32(bytes, pos, version) || !read_u32(bytes, pos, vault.header_.flags) ||
        !read_u64(bytes, pos, vault.header_.genesis_timestamp) || !read_u64(bytes, pos, count)) return std::nullopt;
    if (version != kFormatVersion || vault.header_.flags != 0 || vault.header_.genesis_timestamp != 0 ||
        count > (bytes.size() - kHeaderSize) / (kBlockMetadataSize + kBlockTrailerSize)) {
        return std::nullopt;
    }
    vault.header_.format_version = version;
    vault.header_.total_blocks = count;
    std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(pos), vault.header_.genesis_hash.size(),
                vault.header_.genesis_hash.begin());
    pos += vault.header_.genesis_hash.size();
    if (vault.header_.genesis_hash != genesis_hash()) return std::nullopt;
    vault.blocks_.reserve(static_cast<std::size_t>(count));

    for (std::uint64_t i = 0; i < count; ++i) {
        if (bytes.size() - pos < kBlockMetadataSize) return std::nullopt;
        const std::size_t metadata_start = pos;
        VaultBlock block;
        std::uint64_t payload_size = 0;
        std::uint8_t modality = 0;
        std::uint16_t confidence = 0;
        std::uint32_t reserved = 0;
        if (!read_u64(bytes, pos, block.meta.block_index) || pos >= bytes.size()) return std::nullopt;
        modality = bytes[pos++];
        if (!read_u16(bytes, pos, confidence) || pos >= bytes.size()) return std::nullopt;
        reserved = bytes[pos++];
        if (!read_u64(bytes, pos, payload_size) || bytes.size() - pos < 64) return std::nullopt;
        if (reserved != 0 || !valid_modality(modality) || payload_size > bytes.size() - pos) return std::nullopt;
        block.meta.modality = static_cast<ModalityType>(modality);
        block.meta.confidence_score = confidence;
        block.meta.payload_size = payload_size;
        std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(pos), 32, block.meta.prev_block_hash.begin());
        pos += 32;
        std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(pos), 32, block.meta.payload_hash.begin());
        pos += 32;
        if (pos - metadata_start != kBlockMetadataSize || payload_size > bytes.size() - pos ||
            bytes.size() - pos - static_cast<std::size_t>(payload_size) < kBlockTrailerSize) return std::nullopt;
        block.payload.assign(bytes.begin() + static_cast<std::ptrdiff_t>(pos),
                             bytes.begin() + static_cast<std::ptrdiff_t>(pos + static_cast<std::size_t>(payload_size)));
        pos += static_cast<std::size_t>(payload_size);
        if (!read_u64(bytes, pos, block.payload_crc64) || bytes.size() - pos < 40) return std::nullopt;
        std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(pos), 32, block.block_hash.begin());
        pos += 32;
        if (!std::equal(kEndBlock.begin(), kEndBlock.end(), bytes.begin() + static_cast<std::ptrdiff_t>(pos))) return std::nullopt;
        pos += kEndBlock.size();
        vault.blocks_.push_back(std::move(block));
    }
    if (pos != bytes.size() || !vault.verify()) return std::nullopt;
    return vault;
}

const Sha256Digest& MerkleVault::tip_hash() const noexcept {
    return blocks_.empty() ? header_.genesis_hash : blocks_.back().block_hash;
}

} // namespace rb
