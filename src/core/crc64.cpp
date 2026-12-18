#include "core/crc64.hpp"

namespace rb {

// Table-driven variant for bulk payloads (same polynomial as the constexpr path).
namespace {
struct Crc64Table {
    std::uint64_t t[256]{};
    constexpr Crc64Table() {
        for (std::uint64_t i = 0; i < 256; ++i) {
            std::uint64_t c = i;
            for (int b = 0; b < 8; ++b) c = (c >> 1) ^ (kCrc64Poly & (~(c & 1ULL) + 1ULL));
            t[i] = c;
        }
    }
};
constexpr Crc64Table kTable;
} // namespace

std::uint64_t crc64_fast(const std::uint8_t* data, std::size_t len) {
    std::uint64_t crc = ~0ULL;
    for (std::size_t i = 0; i < len; ++i) {
        crc = kTable.t[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    }
    return ~crc;
}

} // namespace rb
