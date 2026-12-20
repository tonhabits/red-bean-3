#pragma once
// CRC-64/XZ (reflected ECMA polynomial, all-ones init/xorout), used as a per-block checksum.

#include <cstddef>
#include <cstdint>

namespace rb {

inline constexpr std::uint64_t kCrc64Poly = 0xC96C5795D7870F42ULL; // reflected ECMA-182

constexpr std::uint64_t crc64_update(std::uint64_t crc, const std::uint8_t* data, std::size_t len) {
    for (std::size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc >> 1) ^ (kCrc64Poly & (~(crc & 1ULL) + 1ULL));
        }
    }
    return crc;
}

constexpr std::uint64_t crc64(const std::uint8_t* data, std::size_t len) {
    return ~crc64_update(~0ULL, data, len);
}

// Table-driven variant (defined in crc64.cpp) for bulk payloads.
std::uint64_t crc64_fast(const std::uint8_t* data, std::size_t len);

} // namespace rb
