#include "vault/knowledge_codec.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const char* name) {
    if (!ok) {
        std::printf("FAIL %s\n", name);
        ++failures;
    }
}

std::vector<std::uint8_t> bytes_of(const std::string& text) {
    return {text.begin(), text.end()};
}

} // namespace

int main() {
    check(rb::is_valid_proposition_id("biology:bird_1"), "identifier/valid");
    check(!rb::is_valid_proposition_id("bad identifier"), "identifier/reject-space");
    check(!rb::is_valid_proposition_id(""), "identifier/reject-empty");

    rb::MerkleVault vault;
    vault.append(rb::ModalityType::TextAxiom, 10000, bytes_of("RBFACT1\tbird:tweety"));
    vault.append(rb::ModalityType::TextAxiom, 9500, bytes_of("RBFACT1\tsmall:tweety"));
    vault.append(rb::ModalityType::CodeSynthesis, 10000,
                 bytes_of("RBRULE1\tbird:tweety\tcan-fly:tweety"));
    vault.append(rb::ModalityType::CodeSynthesis, 10000,
                 bytes_of("RBRULE1\tcan-fly:tweety,small:tweety\towl-like:tweety"));
    vault.append(rb::ModalityType::TextAxiom, 8000, bytes_of("opaque non-knowledge payload"));

    std::string error;
    auto decoded = rb::decode_knowledge_vault(vault, &error);
    check(decoded.has_value(), "decode/valid-vault");
    if (decoded) {
        check(decoded->facts.size() == 2, "decode/fact-count");
        check(decoded->rules.size() == 2, "decode/rule-count");
        check(decoded->ignored_block_count == 1, "decode/opaque-count");
        check(decoded->facts[0].source_block_index == 0 && decoded->facts[1].source_block_index == 1,
              "decode/fact-source-indices");
        check(decoded->rules[0].source_block_index == 2 && decoded->rules[1].source_block_index == 3,
              "decode/rule-source-indices");

        const rb::GroundedReasoner reasoner;
        auto result = reasoner.infer(decoded->facts, decoded->rules);
        check(result.inference.known_facts.size() == 4, "integration/inference-count");
        bool found_conclusion = false;
        for (const auto& provenance : result.provenance) {
            if (provenance.proposition == "owl-like:tweety") {
                found_conclusion = provenance.supporting_block_indices == std::vector<std::uint64_t>({0, 1, 2, 3});
            }
        }
        check(found_conclusion, "integration/provenance-source-blocks");
    }

    rb::MerkleVault malformed_fact;
    malformed_fact.append(rb::ModalityType::TextAxiom, 10000, bytes_of("RBFACT1\tbad atom"));
    auto invalid = rb::decode_knowledge_vault(malformed_fact, &error);
    check(!invalid && error.find("block 0") != std::string::npos, "validation/invalid-fact-id");

    rb::MerkleVault malformed_rule;
    malformed_rule.append(rb::ModalityType::CodeSynthesis, 10000, bytes_of("RBRULE1\ta,a\tb"));
    invalid = rb::decode_knowledge_vault(malformed_rule, &error);
    check(!invalid && error.find("duplicate rule premise") != std::string::npos,
          "validation/duplicate-premise");

    rb::MerkleVault wrong_modality;
    wrong_modality.append(rb::ModalityType::VisionStruct, 10000, bytes_of("RBFACT1\tbird:tweety"));
    invalid = rb::decode_knowledge_vault(wrong_modality, &error);
    check(!invalid && error.find("requires text modality") != std::string::npos,
          "validation/modality-binding");

    rb::MerkleVault bad_header;
    bad_header.append(rb::ModalityType::TextAxiom, 10000, bytes_of("RBFACT1 bird:tweety"));
    invalid = rb::decode_knowledge_vault(bad_header, &error);
    check(!invalid && error.find("malformed RBFACT1") != std::string::npos,
          "validation/reserved-record-header");

    if (failures == 0) std::printf("test_knowledge_codec: all passed\n");
    return failures == 0 ? 0 : 1;
}
