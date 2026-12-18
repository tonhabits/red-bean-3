#include "core/crc64.hpp"

#include <cstdint>
#include <cstdio>
#include <string_view>

namespace {

int failures = 0;

void expect_eq(std::uint64_t got, std::uint64_t want, const char* what) {
    if (got != want) {
        std::printf("FAIL %s: got %016llx want %016llx\n", what,
                    static_cast<unsigned long long>(got), static_cast<unsigned long long>(want));
        ++failures;
    }
}

} // namespace

int main() {
    // Standard CRC-64/XZ ("123456789" -> 0x995DC9BBDF1939FA with ECMA-182 reflected).
    const auto* s = reinterpret_cast<const std::uint8_t*>("123456789");
    expect_eq(rb::crc64(s, 9), 0x995DC9BBDF1939FAULL, "crc64/check");
    expect_eq(rb::crc64_fast(s, 9), 0x995DC9BBDF1939FAULL, "crc64_fast/check");

    // Empty input: CRC of nothing is 0.
    expect_eq(rb::crc64(s, 0), 0ULL, "crc64/empty");
    expect_eq(rb::crc64_fast(s, 0), 0ULL, "crc64_fast/empty");

    // Incremental API composes: crc(a+b) == update(crc(a), b).
    const auto* ab = reinterpret_cast<const std::uint8_t*>("123456789");
    std::uint64_t inc = ~rb::crc64_update(~0ULL, ab, 4);
    inc = ~rb::crc64_update(~inc, ab + 4, 5);
    expect_eq(inc, 0x995DC9BBDF1939FAULL, "crc64/incremental");

    // Table-driven path must match the constexpr reference on varied data.
    const auto* long_s =
        reinterpret_cast<const std::uint8_t*>("The quick brown fox jumps over the lazy dog, twice; 0123456789!");
    const std::size_t n = 70;
    expect_eq(rb::crc64_fast(long_s, n), rb::crc64(long_s, n), "crc64_fast/matches-reference");

    if (failures == 0) std::printf("test_crc64: all passed\n");
    return failures == 0 ? 0 : 1;
}
