#if defined(_MSC_VER)
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "core/crc64.hpp"
#include "core/sha256.hpp"
#include "vault/knowledge_codec.hpp"
#include "vault/merkle_vault.hpp"
#include "vault/source_allowlist.hpp"
#include "vault/vault_store.hpp"

#include <charconv>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace {

constexpr std::size_t kMaxInputBytes = 1024U * 1024U * 1024U;
constexpr std::size_t kMaxSearchBytes = 1024U * 1024U;

int usage() {
    std::printf(
        "redbean - deterministic local vault foundation\n"
        "usage:\n"
        "  redbean hash <file|->\n"
        "  redbean crc <file|->\n"
        "  redbean vault-init <cartridge.rbn>\n"
        "  redbean vault-add <cartridge.rbn> <modality> <confidence-0..10000> <payload-file>\n"
        "  redbean vault-list <cartridge.rbn>\n"
        "  redbean vault-search <cartridge.rbn> <query-file>  exact byte search\n"
        "  redbean vault-verify <cartridge.rbn>\n"
        "  redbean knowledge-check <cartridge.rbn>\n"
        "  redbean knowledge-infer <cartridge.rbn>\n"
        "  redbean knowledge-query <cartridge.rbn> <proposition-id> [source-allowlist.rba]\n"
        "modalities: text, code, cad, audio, vision, agent, tool\n");
    return 2;
}

std::optional<std::vector<std::uint8_t>> read_input(const char* path, std::string& error,
                                                     std::size_t max_bytes = kMaxInputBytes) {
    const bool use_stdin = path && std::strcmp(path, "-") == 0;
    FILE* file = use_stdin ? stdin : std::fopen(path, "rb");
    if (!file) {
        error = "cannot open input file '" + std::string(path ? path : "") + "'";
        return std::nullopt;
    }

    std::vector<std::uint8_t> data;
    std::uint8_t buffer[16384];
    while (true) {
        const std::size_t count = std::fread(buffer, 1, sizeof(buffer), file);
        if (count > max_bytes - data.size()) {
            error = "input exceeds configured read limit of " + std::to_string(max_bytes) + " bytes";
            if (!use_stdin) std::fclose(file);
            return std::nullopt;
        }
        data.insert(data.end(), buffer, buffer + count);
        if (count < sizeof(buffer)) {
            if (std::ferror(file)) error = "error while reading input";
            break;
        }
    }
    if (!use_stdin && std::fclose(file) != 0 && error.empty()) error = "error while closing input file";
    if (!error.empty()) return std::nullopt;
    return data;
}

std::string digest_hex(const rb::Sha256Digest& digest) {
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(digest.size() * 2);
    for (const auto byte : digest) {
        result.push_back(digits[byte >> 4]);
        result.push_back(digits[byte & 0x0F]);
    }
    return result;
}

void print_digest(const rb::Sha256Digest& digest) {
    std::printf("%s\n", digest_hex(digest).c_str());
}

const char* modality_name(rb::ModalityType modality) {
    switch (modality) {
    case rb::ModalityType::TextAxiom: return "text";
    case rb::ModalityType::CodeSynthesis: return "code";
    case rb::ModalityType::CadGeometry3D: return "cad";
    case rb::ModalityType::AudioSpectral: return "audio";
    case rb::ModalityType::VisionStruct: return "vision";
    case rb::ModalityType::AgenticWorkflow: return "agent";
    case rb::ModalityType::NativeToolBinary: return "tool";
    }
    return "unknown";
}

std::optional<rb::ModalityType> parse_modality(const char* value) {
    const std::string name(value);
    if (name == "text") return rb::ModalityType::TextAxiom;
    if (name == "code") return rb::ModalityType::CodeSynthesis;
    if (name == "cad") return rb::ModalityType::CadGeometry3D;
    if (name == "audio") return rb::ModalityType::AudioSpectral;
    if (name == "vision") return rb::ModalityType::VisionStruct;
    if (name == "agent") return rb::ModalityType::AgenticWorkflow;
    if (name == "tool") return rb::ModalityType::NativeToolBinary;
    return std::nullopt;
}

template <typename Integer>
std::optional<Integer> parse_integer(const char* value) {
    const std::string text(value);
    Integer parsed{};
    const auto result = std::from_chars(text.data(), text.data() + text.size(), parsed);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size()) return std::nullopt;
    return parsed;
}

std::optional<rb::MerkleVault> load_vault(const char* path) {
    std::string error;
    auto vault = rb::load_vault_file(std::filesystem::path(path), &error);
    if (!vault) std::fprintf(stderr, "redbean: %s\n", error.c_str());
    return vault;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 3) return usage();
    const std::string command = argv[1];

    if (command == "hash" || command == "crc") {
        if (argc != 3) return usage();
        std::string error;
        auto data = read_input(argv[2], error);
        if (!data) {
            std::fprintf(stderr, "redbean: %s\n", error.c_str());
            return 1;
        }
        if (command == "hash") {
            print_digest(rb::sha256(data->data(), data->size()));
        } else {
            std::printf("%016llx\n", static_cast<unsigned long long>(rb::crc64_fast(data->data(), data->size())));
        }
        return 0;
    }

    if (command == "vault-init") {
        if (argc != 3) return usage();
        std::error_code ec;
        if (std::filesystem::exists(argv[2], ec)) {
            std::fprintf(stderr, "redbean: destination already exists; refusing to overwrite it\n");
            return 1;
        }
        if (ec) {
            std::fprintf(stderr, "redbean: cannot inspect destination: %s\n", ec.message().c_str());
            return 1;
        }
        std::string error;
        if (!rb::save_vault_file_atomic(rb::MerkleVault{}, std::filesystem::path(argv[2]), &error, false)) {
            std::fprintf(stderr, "redbean: %s\n", error.c_str());
            return 1;
        }
        std::printf("Created empty local vault: %s\n", argv[2]);
        return 0;
    }

    if (command == "vault-add") {
        if (argc != 6) return usage();
        const auto modality = parse_modality(argv[3]);
        const auto confidence = parse_integer<unsigned long>(argv[4]);
        if (!modality || !confidence || *confidence > 10000UL) {
            std::fprintf(stderr, "redbean: invalid modality or confidence (expected 0..10000)\n");
            return 2;
        }
        auto vault = load_vault(argv[2]);
        if (!vault) return 1;
        std::string error;
        auto payload = read_input(argv[5], error);
        if (!payload) {
            std::fprintf(stderr, "redbean: %s\n", error.c_str());
            return 1;
        }
        vault->append(*modality, static_cast<std::uint16_t>(*confidence), *payload);
        if (!rb::save_vault_file_atomic(*vault, std::filesystem::path(argv[2]), &error)) {
            std::fprintf(stderr, "redbean: %s\n", error.c_str());
            return 1;
        }
        std::printf("Appended block %zu (%s, %zu bytes)\n", vault->block_count() - 1,
                    modality_name(*modality), payload->size());
        return 0;
    }

    if (command == "vault-search") {
        if (argc != 4) return usage();
        auto vault = load_vault(argv[2]);
        if (!vault) return 1;
        std::string error;
        auto query = read_input(argv[3], error, kMaxSearchBytes);
        if (!query) {
            std::fprintf(stderr, "redbean: %s\n", error.c_str());
            return 1;
        }
        if (query->empty()) {
            std::fprintf(stderr, "redbean: search query must not be empty\n");
            return 2;
        }
        const auto result = vault->find_exact(*query);
        for (const auto& match : result.matches) {
            const auto& block = vault->blocks()[static_cast<std::size_t>(match.block_index)];
            std::printf("%llu\t%zu\t%s\t%u\n",
                        static_cast<unsigned long long>(match.block_index), match.byte_offset,
                        modality_name(block.meta.modality), static_cast<unsigned>(block.meta.confidence_score));
        }
        std::printf("%zu match(es)%s\n", result.matches.size(), result.truncated ? " (results truncated at 100000)" : "");
        return 0;
    }

    if (command == "knowledge-check" || command == "knowledge-infer" || command == "knowledge-query") {
        const bool query_command = command == "knowledge-query";
        if ((!query_command && argc != 3) || (query_command && (argc < 4 || argc > 5))) return usage();
        if (query_command && !rb::is_valid_proposition_id(argv[3])) {
            std::fprintf(stderr, "redbean: invalid proposition identifier\n");
            return 2;
        }
        auto vault = load_vault(argv[2]);
        if (!vault) return 1;
        std::string error;
        auto knowledge = rb::decode_knowledge_vault(*vault, &error);
        if (!knowledge) {
            std::fprintf(stderr, "redbean: knowledge schema invalid: %s\n", error.c_str());
            return 1;
        }
        if (command == "knowledge-check") {
            std::printf("OK: %zu fact(s), %zu rule(s), %zu opaque block(s) ignored\n",
                        knowledge->facts.size(), knowledge->rules.size(), knowledge->ignored_block_count);
            return 0;
        }

        const rb::GroundedReasoner reasoner;
        if (query_command) {
            std::optional<rb::SourceAllowlist> allowlist;
            if (argc == 5) {
                auto loaded_allowlist = rb::load_source_allowlist(argv[4], &error);
                if (!loaded_allowlist) {
                    std::fprintf(stderr, "redbean: invalid source allowlist: %s\n", error.c_str());
                    return 1;
                }
                allowlist = std::move(*loaded_allowlist);
            }
            const auto query = reasoner.query(knowledge->facts, knowledge->rules, argv[3]);
            if (query.status == rb::GroundedQueryStatus::NotFound) {
                std::printf("NULL\n");
                return 0;
            }
            if (query.status == rb::GroundedQueryStatus::Incomplete) {
                std::printf("INCOMPLETE: inference limit reached; absence is not established\n");
                return 3;
            }
            bool all_allowlisted = allowlist.has_value();
            for (const auto block_index : query.supporting_block_indices) {
                if (block_index >= vault->blocks().size()) {
                    std::fprintf(stderr, "redbean: internal provenance index is outside the loaded vault\n");
                    return 1;
                }
                const auto& source_block = vault->blocks()[static_cast<std::size_t>(block_index)];
                if (!allowlist || !rb::is_source_allowlisted(*allowlist, source_block.meta.payload_hash)) {
                    all_allowlisted = false;
                }
            }
            const char* review_status = !allowlist ? "NOT_CONFIGURED" :
                                       (all_allowlisted ? "LOCAL_ALLOWLISTED" : "PARTIAL_OR_UNREVIEWED");
            std::printf("SUPPORTED\t%s\tsource_review=%s\tblocks=", argv[3], review_status);
            for (std::size_t index = 0; index < query.supporting_block_indices.size(); ++index) {
                const auto block_index = query.supporting_block_indices[index];
                const auto& source_block = vault->blocks()[static_cast<std::size_t>(block_index)];
                const bool allowed = allowlist && rb::is_source_allowlisted(*allowlist, source_block.meta.payload_hash);
                if (index != 0) std::printf(",");
                std::printf("%llu:%s:%s", static_cast<unsigned long long>(block_index),
                            digest_hex(source_block.meta.payload_hash).c_str(),
                            allowed ? "ALLOWLISTED" : "UNREVIEWED");
            }
            std::printf("\n");
            return 0;
        }
        const auto result = reasoner.infer(knowledge->facts, knowledge->rules);
        std::set<std::string> derived;
        for (const auto& derivation : result.inference.derivations) derived.insert(derivation.conclusion);
        for (std::size_t index = 0; index < result.inference.known_facts.size(); ++index) {
            const auto& proposition = result.inference.known_facts[index];
            std::printf("%s\t%s\tblocks=", derived.contains(proposition) ? "DERIVED" : "FACT",
                        proposition.c_str());
            const auto& sources = result.provenance[index].supporting_block_indices;
            for (std::size_t source = 0; source < sources.size(); ++source) {
                if (source != 0) std::printf(",");
                std::printf("%llu", static_cast<unsigned long long>(sources[source]));
            }
            std::printf("\n");
        }
        std::printf("Inference %s: %zu fact(s), %zu derivation(s)\n",
                    result.inference.limit_reached ? "INCOMPLETE (limit reached)" : "COMPLETE",
                    result.inference.known_facts.size(), result.inference.derivations.size());
        return result.inference.limit_reached ? 3 : 0;
    }

    if (command == "vault-list" || command == "vault-verify") {
        if (argc != 3) return usage();
        auto vault = load_vault(argv[2]);
        if (!vault) return 1;
        if (command == "vault-verify") {
            std::printf("OK: %zu blocks, tip %02x%02x%02x%02x...\n", vault->block_count(),
                        vault->tip_hash()[0], vault->tip_hash()[1], vault->tip_hash()[2], vault->tip_hash()[3]);
        } else {
            for (const auto& block : vault->blocks()) {
                std::printf("%llu\t%s\t%u\t%llu bytes\t",
                            static_cast<unsigned long long>(block.meta.block_index),
                            modality_name(block.meta.modality), static_cast<unsigned>(block.meta.confidence_score),
                            static_cast<unsigned long long>(block.meta.payload_size));
                print_digest(block.meta.payload_hash);
            }
        }
        return 0;
    }

    return usage();
}
