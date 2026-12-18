#pragma once
// Minimal SHA-256 (FIPS 180-4) for Merkle vault chaining.

#include <array>
#include <cstddef>
#include <cstdint>

namespace rb {

using Sha256Digest = std::array<std::uint8_t, 32>;

// One-shot hash of a full buffer.
Sha256Digest sha256(const std::uint8_t* data, std::size_t len);

// Incremental hashing for streaming / chained blocks.
class Sha256 {
  public:
    Sha256();
    void update(const std::uint8_t* data, std::size_t len);
    Sha256Digest final();

  private:
    void compress(const std::uint8_t block[64]);
    std::uint32_t h_[8];
    std::uint8_t buf_[64];
    std::size_t buf_len_ = 0;
    std::uint64_t total_len_ = 0;
};

} // namespace rb
