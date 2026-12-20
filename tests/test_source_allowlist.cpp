#include "vault/source_allowlist.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

int failures = 0;

void check(bool ok, const char* name) {
    if (!ok) {
        std::printf("FAIL %s\n", name);
        ++failures;
    }
}

std::string hex(const rb::Sha256Digest& digest) {
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(64);
    for (const auto byte : digest) {
        result.push_back(digits[byte >> 4]);
        result.push_back(digits[byte & 0x0F]);
    }
    return result;
}

void write_text(const std::filesystem::path& path, const std::string& contents) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(contents.data(), static_cast<std::streamsize>(contents.size()));
}

} // namespace

int main() {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto directory = std::filesystem::temp_directory_path() /
                           ("redbean-allowlist-test-" + std::to_string(stamp));
    std::error_code ec;
    check(std::filesystem::create_directory(directory, ec), "setup/temp-directory");
    if (ec || !std::filesystem::exists(directory)) return 1;

    const std::uint8_t alpha_bytes[] = {'a'};
    const std::uint8_t beta_bytes[] = {'b'};
    auto alpha = rb::sha256(alpha_bytes, sizeof(alpha_bytes));
    auto beta = rb::sha256(beta_bytes, sizeof(beta_bytes));
    if (beta < alpha) std::swap(alpha, beta);

    const auto path = directory / "sources.rba";
    const auto alpha_hex = hex(alpha);
    const auto beta_hex = hex(beta);
    write_text(path, "RBAL1\n" + alpha_hex + "\n" + beta_hex + "\n");
    std::string error;
    auto allowlist = rb::load_source_allowlist(path, &error);
    check(allowlist.has_value(), "parse/valid");
    if (allowlist) {
        check(allowlist->size() == 2, "parse/count");
        check(rb::is_source_allowlisted(*allowlist, alpha), "lookup/first");
        check(rb::is_source_allowlisted(*allowlist, beta), "lookup/second");
    }

    write_text(path, "RBAL1\n" + beta_hex + "\n" + alpha_hex + "\n");
    check(!rb::load_source_allowlist(path, &error), "validation/unsorted");

    write_text(path, "RBAL1\n" + alpha_hex + "\n" + alpha_hex + "\n");
    check(!rb::load_source_allowlist(path, &error), "validation/duplicate");

    auto uppercase = alpha_hex;
    std::replace(uppercase.begin(), uppercase.end(), 'a', 'A');
    write_text(path, "RBAL1\n" + uppercase + "\n");
    check(!rb::load_source_allowlist(path, &error), "validation/noncanonical-hex");

    write_text(path, "RBAL1\n" + alpha_hex);
    check(!rb::load_source_allowlist(path, &error), "validation/missing-final-newline");

    write_text(path, "RBAL1\n");
    allowlist = rb::load_source_allowlist(path, &error);
    check(allowlist && allowlist->empty(), "parse/empty-policy");

    check(!rb::load_source_allowlist(directory / "missing.rba", &error), "load/missing-file");
    std::filesystem::remove_all(directory, ec);
    check(!ec, "cleanup/temp-directory");

    if (failures == 0) std::printf("test_source_allowlist: all passed\n");
    return failures == 0 ? 0 : 1;
}
