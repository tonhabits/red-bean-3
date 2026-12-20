#include "vault/merkle_vault.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

std::vector<std::uint8_t> bytes_of(const std::string& s) {
    return std::vector<std::uint8_t>(s.begin(), s.end());
}

} // namespace

int main() {
    rb::MerkleVault v;
    v.append(rb::ModalityType::TextAxiom, 10000, bytes_of("first axiom"));
    v.append(rb::ModalityType::CodeSynthesis, 9900, bytes_of("int main(){}"));
    v.append(rb::ModalityType::VisionStruct, 9800, bytes_of("morton"));

    check(v.block_count() == 3, "append/count");
    check(v.header().total_blocks == 3, "append/header-count");
    check(v.verify(), "verify/clean");

    // Exact byte search is deterministic and returns every (including overlapping) occurrence.
    rb::MerkleVault searchable;
    searchable.append(rb::ModalityType::TextAxiom, 10000, {0x61, 0x62, 0x61, 0x62, 0x61});
    searchable.append(rb::ModalityType::CodeSynthesis, 9000, {0x00, 0xFF, 0x00, 0xFF});
    const auto overlapping = searchable.find_exact({0x61, 0x62, 0x61});
    check(overlapping.matches.size() == 2 && !overlapping.truncated, "search/overlapping-count");
    if (overlapping.matches.size() == 2) {
        check(overlapping.matches[0].block_index == 0 && overlapping.matches[0].byte_offset == 0, "search/first-offset");
        check(overlapping.matches[1].block_index == 0 && overlapping.matches[1].byte_offset == 2, "search/overlap-offset");
    }
    const auto binary_matches = searchable.find_exact({0x00, 0xFF});
    check(binary_matches.matches.size() == 2, "search/binary-count");
    if (binary_matches.matches.size() == 2) {
        check(binary_matches.matches[0].block_index == 1 && binary_matches.matches[0].byte_offset == 0, "search/binary-first");
        check(binary_matches.matches[1].block_index == 1 && binary_matches.matches[1].byte_offset == 2, "search/binary-second");
    }
    check(searchable.find_exact({}).matches.empty(), "search/empty-query");
    check(searchable.find_exact({0x7F}).matches.empty(), "search/no-match");
    const auto limited = searchable.find_exact({0x61}, 1);
    check(limited.matches.size() == 1 && limited.truncated, "search/result-limit");
    const auto zero_limit = searchable.find_exact({0x61}, 0);
    check(zero_limit.matches.empty() && zero_limit.truncated, "search/zero-limit");
    auto searchable_back = rb::MerkleVault::deserialize(searchable.serialize());
    check(searchable_back && searchable_back->find_exact({0x61, 0x62, 0x61}).matches.size() == 2,
          "search/roundtrip");

    // Each block links to the preceding block digest, not merely its payload digest.
    check(v.blocks()[0].meta.prev_block_hash == v.header().genesis_hash, "chain/genesis-link");
    check(v.blocks()[1].meta.prev_block_hash == v.blocks()[0].block_hash, "chain/second-link");
    check(v.blocks()[2].meta.prev_block_hash == v.blocks()[1].block_hash, "chain/third-link");

    // Round-trip through the binary cartridge format.
    auto blob = v.serialize();
    auto back = rb::MerkleVault::deserialize(blob);
    check(back.has_value(), "serialize/roundtrip");
    if (back) {
        check(back->block_count() == 3, "serialize/count");
        check(back->verify(), "serialize/verify");
        check(back->tip_hash() == v.tip_hash(), "serialize/tip");
        check(back->blocks()[2].payload == bytes_of("morton"), "serialize/payload");
    }

    // The v1 header is 64 bytes and block metadata is 84 bytes.
    // Tampering with payload, metadata, CRC, or the terminal marker is rejected.
    constexpr std::size_t first_payload = 64 + 84;
    auto tampered_payload = blob;
    tampered_payload[first_payload] ^= 0xFF;
    check(!rb::MerkleVault::deserialize(tampered_payload).has_value(), "tamper/payload-rejected");

    auto tampered_metadata = blob;
    tampered_metadata[64 + 8] ^= 0x01;
    check(!rb::MerkleVault::deserialize(tampered_metadata).has_value(), "tamper/metadata-rejected");

    auto tampered_crc = blob;
    const std::size_t first_crc = first_payload + std::string("first axiom").size();
    tampered_crc[first_crc] ^= 0x01;
    check(!rb::MerkleVault::deserialize(tampered_crc).has_value(), "tamper/crc-rejected");

    auto tampered_footer = blob;
    tampered_footer.back() ^= 0x01;
    check(!rb::MerkleVault::deserialize(tampered_footer).has_value(), "tamper/footer-rejected");

    auto tampered_header = blob;
    tampered_header[12] = 0x01; // Unsupported flag bit in v1.
    check(!rb::MerkleVault::deserialize(tampered_header).has_value(), "tamper/header-rejected");

    // Empty payloads are valid and retain their exact metadata across round-trip.
    rb::MerkleVault empty_payload_vault;
    empty_payload_vault.append(rb::ModalityType::TextAxiom, 0, {});
    auto empty_payload_back = rb::MerkleVault::deserialize(empty_payload_vault.serialize());
    check(empty_payload_back.has_value(), "empty-payload/roundtrip");
    if (empty_payload_back) {
        check(empty_payload_back->blocks()[0].payload.empty(), "empty-payload/preserved");
        check(empty_payload_back->verify(), "empty-payload/verify");
    }

    // Truncation + recovery: cut the last 10 bytes of the cartridge.
    auto cut = blob;
    cut.resize(cut.size() - 10);
    auto cut_v = rb::MerkleVault::deserialize(cut);
    check(!cut_v.has_value(), "truncate/rejected");

    // In-memory truncation recovery keeps the valid prefix.
    rb::MerkleVault v2;
    v2.append(rb::ModalityType::TextAxiom, 10000, bytes_of("a"));
    v2.append(rb::ModalityType::TextAxiom, 10000, bytes_of("b"));
    auto v2blob = v2.serialize();
    auto v2cut = v2blob;
    v2cut.resize(v2cut.size() - 20);
    auto v2back = rb::MerkleVault::deserialize(v2cut);
    check(!v2back.has_value(), "recover/truncated-rejected-on-open");

    if (failures == 0) std::printf("test_merkle_vault: all passed\n");
    return failures == 0 ? 0 : 1;
}
