#if defined(_MSC_VER)
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "core/crc64.hpp"
#include "core/planner.hpp"
#include "core/retrieval_index.hpp"
#include "core/sha256.hpp"
#include "vault/knowledge_codec.hpp"
#include "vault/merkle_vault.hpp"
#include "vault/vault_store.hpp"

#include <charconv>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <system_error>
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
        "  redbean retrieve <cartridge.rbn> <query> [limit]\n"
        "  redbean plan <cartridge.rbn> <goal>\n"
        "  redbean query <cartridge.rbn> <goal>\n"
        "  redbean count <cartridge.rbn> <pattern>\n"
        "  redbean reinforce <cartridge.rbn>\n"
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

void print_digest(const rb::Sha256Digest& digest) {
    for (const auto byte : digest) std::printf("%02x", byte);
    std::printf("\n");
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

    if (command == "knowledge-check" || command == "knowledge-infer") {
        if (argc != 3) return usage();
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

    if (command == "retrieve") {
        if (argc != 4 && argc != 5) return usage();
        auto vault = load_vault(argv[2]);
        if (!vault) return 1;
        std::string error;
        auto knowledge = rb::decode_knowledge_vault(*vault, &error);
        if (!knowledge) {
            std::fprintf(stderr, "redbean: knowledge schema invalid: %s\n", error.c_str());
            return 1;
        }
        std::size_t limit = 20;
        if (argc == 5) {
            const auto parsed = parse_integer<unsigned long>(argv[4]);
            if (!parsed || *parsed == 0) {
                std::fprintf(stderr, "redbean: invalid limit (expected positive integer)\n");
                return 2;
            }
            limit = static_cast<std::size_t>(*parsed);
        }
        const rb::RetrievalIndex index(*knowledge);
        const auto matches = index.search(argv[3], limit);
        for (const auto& match : matches) {
            std::printf("%llu\t%s\t%zu\t%s\n", static_cast<unsigned long long>(match.block_index),
                        match.is_rule ? "rule" : "fact", match.score, match.atom.c_str());
        }
        std::printf("%zu match(es) from %zu fact(s), %zu rule(s), %zu term(s)\n", matches.size(),
                    index.fact_count(), index.rule_count(), index.term_count());
        return 0;
    }

    if (command == "reinforce") {
        if (argc != 3) return usage();
        auto vault = load_vault(argv[2]);
        if (!vault) return 1;
        std::string error;
        auto knowledge = rb::decode_knowledge_vault(*vault, &error);
        if (!knowledge) {
            std::fprintf(stderr, "redbean: knowledge schema invalid: %s\n", error.c_str());
            return 1;
        }
        const rb::GroundedReasoner reasoner;
        const auto inferred = reasoner.infer(knowledge->facts, knowledge->rules);
        std::set<std::string> known;
        for (const auto& fact : knowledge->facts) known.insert(fact.proposition);

        std::size_t appended = 0;
        for (const auto& fact : inferred.inference.known_facts) {
            if (known.contains(fact)) continue;
            const std::string payload = "RBFACT1\t" + fact;
            vault->append(rb::ModalityType::TextAxiom, 10000,
                          std::vector<std::uint8_t>(payload.begin(), payload.end()));
            ++appended;
        }
        if (appended > 0 &&
            !rb::save_vault_file_atomic(*vault, std::filesystem::path(argv[2]), &error)) {
            std::fprintf(stderr, "redbean: %s\n", error.c_str());
            return 1;
        }
        std::printf("APPENDED\t%zu\n", appended);
        std::printf("TOTAL_BLOCKS\t%zu\n", vault->block_count());
        return 0;
    }

    if (command == "count") {
        if (argc != 4) return usage();
        auto vault = load_vault(argv[2]);
        if (!vault) return 1;
        std::string error;
        auto knowledge = rb::decode_knowledge_vault(*vault, &error);
        if (!knowledge) {
            std::fprintf(stderr, "redbean: knowledge schema invalid: %s\n", error.c_str());
            return 1;
        }
        const rb::GroundedReasoner reasoner;
        const auto inferred = reasoner.infer(knowledge->facts, knowledge->rules);
        std::size_t count = 0;
        for (const auto& fact : inferred.inference.known_facts) {
            rb::Substitution substitution;
            if (rb::unify_atom(argv[3], fact, substitution)) ++count;
        }
        std::printf("COUNT\t%zu\n", count);
        return 0;
    }

    if (command == "query") {
        if (argc != 4) return usage();
        auto vault = load_vault(argv[2]);
        if (!vault) return 1;
        std::string error;
        auto knowledge = rb::decode_knowledge_vault(*vault, &error);
        if (!knowledge) {
            std::fprintf(stderr, "redbean: knowledge schema invalid: %s\n", error.c_str());
            return 1;
        }
        const std::string goal = argv[3];
        const rb::GroundedReasoner reasoner;
        const auto inferred = reasoner.infer(knowledge->facts, knowledge->rules);
        if (rb::atom_has_variable(goal)) {
            std::size_t match_count = 0;
            for (const auto& fact : inferred.inference.known_facts) {
                rb::Substitution substitution;
                if (!rb::unify_atom(goal, fact, substitution)) continue;
                std::printf("MATCH\t%s\n", fact.c_str());
                ++match_count;
            }
            std::printf("MATCHES\t%zu\n", match_count);
            return match_count > 0 ? 0 : 4;
        }
        bool derived = false;
        std::string sources;
        for (std::size_t i = 0; i < inferred.inference.known_facts.size(); ++i) {
            if (inferred.inference.known_facts[i] != goal) continue;
            derived = true;
            const auto& support = inferred.provenance[i].supporting_block_indices;
            for (std::size_t s = 0; s < support.size(); ++s) {
                if (s) sources += ",";
                sources += std::to_string(support[s]);
            }
            break;
        }
        const rb::Planner planner(*knowledge);
        const auto plan = planner.plan(goal);
        std::printf("GOAL\t%s\n", goal.c_str());
        std::printf("INFERRED\t%s\n", derived ? "yes" : "no");
        if (derived) std::printf("SOURCES\t%s\n", sources.c_str());
        std::printf("PLAN\t%s\tsteps=%zu\n", plan.success ? "OK" : "NO_PLAN", plan.steps.size());
        if (!plan.success) {
            for (const auto& atom : plan.missing) std::printf("MISSING\t%s\n", atom.c_str());
        }
        return (derived && plan.success) ? 0 : 4;
    }

    if (command == "plan") {
        if (argc != 4) return usage();
        auto vault = load_vault(argv[2]);
        if (!vault) return 1;
        std::string error;
        auto knowledge = rb::decode_knowledge_vault(*vault, &error);
        if (!knowledge) {
            std::fprintf(stderr, "redbean: knowledge schema invalid: %s\n", error.c_str());
            return 1;
        }
        const rb::Planner planner(*knowledge);
        const auto result = planner.plan(argv[3]);
        if (result.success) {
            for (std::size_t i = 0; i < result.steps.size(); ++i) {
                const auto& step = result.steps[i];
                std::printf("STEP %zu\trule_block=%llu\t", i + 1,
                            static_cast<unsigned long long>(step.rule_block_index));
                for (std::size_t p = 0; p < step.premises.size(); ++p) {
                    if (p) std::printf(",");
                    std::printf("%s", step.premises[p].c_str());
                }
                std::printf(" => %s\n", step.conclusion.c_str());
            }
            std::printf("PLAN OK: %zu step(s) for %s\n", result.steps.size(), argv[3]);
            return 0;
        }
        std::printf("NO_PLAN: %s\n", argv[3]);
        for (const auto& atom : result.missing) std::printf("MISSING\t%s\n", atom.c_str());
        return 4;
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
