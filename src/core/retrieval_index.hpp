#pragma once

#include "vault/knowledge_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace rb {

struct RetrievalMatch {
    std::uint64_t block_index = 0;
    bool is_rule = false;
    std::size_t score = 0;
    std::string atom;
};

// Deterministic inverted index over decoded knowledge records (facts and Horn rules).
// It is a lexical index: no embeddings, no semantic ranking; ties are broken by block index.
class RetrievalIndex {
  public:
    explicit RetrievalIndex(const KnowledgeBase& knowledge);

    [[nodiscard]] std::size_t fact_count() const noexcept { return fact_count_; }
    [[nodiscard]] std::size_t rule_count() const noexcept { return rule_count_; }
    [[nodiscard]] std::size_t term_count() const noexcept { return postings_.size(); }

    [[nodiscard]] std::vector<RetrievalMatch> search(const std::string& query,
                                                     std::size_t limit = 20) const;

  private:
    struct Record {
        std::uint64_t block_index = 0;
        bool is_rule = false;
        std::string atom;
        std::set<std::string> tokens;
    };

    void index_record(Record record);

    std::size_t fact_count_ = 0;
    std::size_t rule_count_ = 0;
    std::vector<Record> records_;
    std::map<std::string, std::vector<std::size_t>> postings_;
    std::map<std::string, std::vector<std::size_t>> exact_;
};

} // namespace rb
