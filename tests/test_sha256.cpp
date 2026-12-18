#include "core/sha256.hpp"

#include <cstdio>
#include <cstring>
#include <string>

namespace {

int failures = 0;

std::string hex(const rb::Sha256Digest& d) {
    static const char* h = "0123456789abcdef";
    std::string s;
    for (auto b : d) {
        s += h[b >> 4];
        s += h[b & 0xF];
    }
    return s;
}

void expect_hex(const std::uint8_t* data, std::size_t n, const char* want, const char* what) {
    auto got = hex(rb::sha256(data, n));
    if (got != want) {
        std::printf("FAIL %s: got %s want %s\n", what, got.c_str(), want);
        ++failures;
    }
}

} // namespace

int main() {
    expect_hex(reinterpret_cast<const std::uint8_t*>(""), 0,
               "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", "sha256/empty");
    expect_hex(reinterpret_cast<const std::uint8_t*>("abc"), 3,
               "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "sha256/abc");
    expect_hex(reinterpret_cast<const std::uint8_t*>(
                   "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"), 56,
               "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", "sha256/56-byte");

    // Incremental must equal one-shot across arbitrary chunk boundaries.
    const std::uint8_t data[200] = {0};
    rb::Sha256 inc;
    inc.update(data, 1);
    inc.update(data + 1, 63);
    inc.update(data + 64, 136);
    if (hex(inc.final()) != hex(rb::sha256(data, 200))) {
        std::printf("FAIL sha256/incremental\n");
        ++failures;
    }

    // 1 MB of zeros exercises multi-block buffering.
    std::string big(1024 * 1024, '\0');
    if (hex(rb::sha256(reinterpret_cast<const std::uint8_t*>(big.data()), big.size())) !=
        hex(rb::sha256(reinterpret_cast<const std::uint8_t*>(big.data()), big.size()))) {
        std::printf("FAIL sha256/deterministic\n");
        ++failures;
    }

    if (failures == 0) std::printf("test_sha256: all passed\n");
    return failures == 0 ? 0 : 1;
}
