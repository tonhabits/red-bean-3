#include "vault/vault_store.hpp"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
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

std::vector<std::uint8_t> bytes_of(const std::string& value) {
    return {value.begin(), value.end()};
}

} // namespace

int main() {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto directory = std::filesystem::temp_directory_path() /
                           ("redbean-vault-store-test-" + std::to_string(stamp));
    std::error_code ec;
    check(std::filesystem::create_directory(directory, ec), "setup/temp-directory");
    if (ec || !std::filesystem::exists(directory)) return 1;

    const auto path = directory / "knowledge.rbn";
    rb::MerkleVault vault;
    vault.append(rb::ModalityType::TextAxiom, 9750, bytes_of("offline fact"));

    std::string error;
    check(rb::save_vault_file_atomic(vault, path, &error), "save/first");
    auto loaded = rb::load_vault_file(path, &error);
    check(loaded.has_value(), "load/first");
    if (loaded) {
        check(loaded->block_count() == 1, "load/count-first");
        check(loaded->blocks()[0].payload == bytes_of("offline fact"), "load/payload-first");
    }

    rb::MerkleVault competing_vault;
    competing_vault.append(rb::ModalityType::TextAxiom, 10000, bytes_of("must not replace"));
    check(!rb::save_vault_file_atomic(competing_vault, path, &error, false), "save/no-replace-rejected");
    loaded = rb::load_vault_file(path, &error);
    check(loaded && loaded->blocks()[0].payload == bytes_of("offline fact"), "save/no-replace-preserves-original");

    vault.append(rb::ModalityType::CodeSynthesis, 9000, bytes_of("int main() {}"));
    check(rb::save_vault_file_atomic(vault, path, &error), "save/replace");
    loaded = rb::load_vault_file(path, &error);
    check(loaded.has_value(), "load/replaced");
    if (loaded) {
        check(loaded->block_count() == 2, "load/count-replaced");
        check(loaded->verify(), "load/verify-replaced");
    }

    {
        std::ofstream corrupt(path, std::ios::binary | std::ios::trunc);
        corrupt << "not an rbn";
    }
    check(!rb::load_vault_file(path, &error).has_value(), "load/corruption-rejected");

    const auto absent_parent = directory / "missing" / "vault.rbn";
    check(!rb::save_vault_file_atomic(vault, absent_parent, &error), "save/missing-parent-rejected");

    std::filesystem::remove_all(directory, ec);
    check(!ec, "cleanup/temp-directory");
    if (failures == 0) std::printf("test_vault_store: all passed\n");
    return failures == 0 ? 0 : 1;
}
