#include "core/retrieval_index.hpp"

#include <algorithm>
#include <cctype>
#include <string_view>
#include <utility>

namespace rb {
namespace {

std::string lower(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (const unsigned char c : text) {
        out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
}

std::vector<std::string> tokenize(std::string_view text) {
    std::vector<std::string> tokens;
    std::string current;
    for (const unsigned char c : text) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            current.push_back(static_cast<char>(std::tolower(c)));
        } else if (!current.empty()) {
            tokens.push_back(current);
            current.clear();
        }
    }
    if (!current.empty()) tokens.push_back(current);
    return tokens;
}

} // namespace

RetrievalIndex::RetrievalIndex(const KnowledgeBase& knowledge) {
    for (const auto& fact : knowledge.facts) {
        Record record;
        record.block_index = fact.source_block_index;
        record.is_rule = false;
        record.atom = fact.proposition;
        for (auto token : tokenize(fact.proposition)) record.tokens.insert(std::move(token));
        ++fact_count_;
        index_record(std::move(record));
    }

    for (const auto& rule : knowledge.rules) {
        Record record;
        record.block_index = rule.source_block_index;
        record.is_rule = true;
        record.atom = rule.rule.conclusion;
        for (auto token : tokenize(rule.rule.conclusion)) record.tokens.insert(std::move(token));
        for (const auto& premise : rule.rule.premises) {
            for (auto token : tokenize(premise)) record.tokens.insert(std::move(token));
        }
        ++rule_count_;
        index_record(std::move(record));
    }
}

void RetrievalIndex::index_record(Record record) {
    const std::size_t id = records_.size();
    for (const auto& token : record.tokens) postings_[token].push_back(id);
    records_.push_back(std::move(record));
}

std::vector<RetrievalMatch> RetrievalIndex::search(const std::string& query, std::size_t limit) const {
    std::vector<RetrievalMatch> matches;
    if (limit == 0) return matches;

    const std::string normalized = lower(query);
    std::set<std::string> query_tokens;
    for (auto token : tokenize(query)) query_tokens.insert(std::move(token));
    if (normalized.empty() && query_tokens.empty()) return matches;

    std::set<std::size_t> candidates;
    bool first_token = true;
    for (const auto& token : query_tokens) {
        const auto it = postings_.find(token);
        if (it == postings_.end()) {
            candidates.clear();
            break;
        }
        if (first_token) {
            candidates.insert(it->second.begin(), it->second.end());
            first_token = false;
        } else {
            std::set<std::size_t> intersection;
            for (const std::size_t id : it->second) {
                if (candidates.contains(id)) intersection.insert(id);
            }
            candidates.swap(intersection);
        }
        if (candidates.empty()) break;
    }

    for (const std::size_t id : candidates) {
        const auto& record = records_[id];
        std::size_t score = 0;
        if (!normalized.empty() && lower(record.atom) == normalized) score += 1000;
        for (const auto& token : query_tokens) {
            if (record.tokens.contains(token)) score += 10;
        }
        if (score == 0) continue;
        RetrievalMatch match;
        match.block_index = record.block_index;
        match.is_rule = record.is_rule;
        match.score = score;
        match.atom = record.atom;
        matches.push_back(std::move(match));
    }

    std::sort(matches.begin(), matches.end(), [](const RetrievalMatch& a, const RetrievalMatch& b) {
        if (a.score != b.score) return a.score > b.score;
        if (a.block_index != b.block_index) return a.block_index < b.block_index;
        return a.is_rule < b.is_rule;
    });

    if (matches.size() > limit) matches.resize(limit);
    return matches;
}

} // namespace rb
