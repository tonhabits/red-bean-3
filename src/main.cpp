#if defined(_MSC_VER)
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "core/crc64.hpp"
#include "core/sha256.hpp"
#include "vault/merkle_vault.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

int usage() {
    std::printf(
        "redbean - deterministic vault engine (early foundation build)\n"
        "usage:\n"
        "  redbean hash <file|->     print sha256 of a file or stdin\n"
        "  redbean crc <file|->      print crc64 of a file or stdin\n"
        "  redbean vault-verify <cartridge.rbn>\n"
        "                            verify the Merkle chain of a cartridge\n");
    return 2;
}

std::vector<std::uint8_t> read_input(const char* path) {
    std::vector<std::uint8_t> data;
    FILE* f = path && std::strcmp(path, "-") != 0 ? std::fopen(path, "rb") : stdin;
    if (!f) return data;
    std::uint8_t buf[4096];
    std::size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) data.insert(data.end(), buf, buf + n);
    if (f != stdin) std::fclose(f);
    return data;
}

void print_digest(const rb::Sha256Digest& d) {
    for (auto b : d) std::printf("%02x", b);
    std::printf("\n");
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 3) return usage();
    const std::string cmd = argv[1];
    if (cmd == "hash") {
        auto data = read_input(argv[2]);
        print_digest(rb::sha256(data.data(), data.size()));
        return 0;
    }
    if (cmd == "crc") {
        auto data = read_input(argv[2]);
        std::printf("%016llx\n", static_cast<unsigned long long>(rb::crc64_fast(data.data(), data.size())));
        return 0;
    }
    if (cmd == "vault-verify") {
        auto data = read_input(argv[2]);
        auto v = rb::MerkleVault::deserialize(data);
        if (!v) {
            std::printf("INVALID: chain broken or truncated\n");
            return 1;
        }
        std::printf("OK: %zu blocks, tip %02x%02x%02x%02x...\n", v->block_count(),
                    v->tip_hash()[0], v->tip_hash()[1], v->tip_hash()[2], v->tip_hash()[3]);
        return 0;
    }
    return usage();
}
