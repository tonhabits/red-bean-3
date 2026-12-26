// Benchmark in-process RetrievalIndex: index build + query latency pada skala ribuan blok.
// Pemakaian: retrieval_bench [facts] [rules] [queries]
#include "core/retrieval_index.hpp"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

std::string make_fact(std::size_t i) {
    const std::size_t subject = i % 500;
    const std::size_t predicate = i % 17;
    return "prop-" + std::to_string(predicate) + ":entitas-" + std::to_string(subject) + "-" +
           std::to_string(i);
}

std::string make_rule(std::size_t i) {
    const std::size_t subject = i % 500;
    return "turunan-" + std::to_string(i % 13) + ":entitas-" + std::to_string(subject);
}

} // namespace

int main(int argc, char** argv) {
    const std::size_t fact_count = argc > 1 ? static_cast<std::size_t>(std::atoll(argv[1])) : 5000;
    const std::size_t rule_count = argc > 2 ? static_cast<std::size_t>(std::atoll(argv[2])) : 1000;
    const std::size_t query_count = argc > 3 ? static_cast<std::size_t>(std::atoll(argv[3])) : 10000;

    rb::KnowledgeBase knowledge;
    knowledge.facts.reserve(fact_count);
    knowledge.rules.reserve(rule_count);

    for (std::size_t i = 0; i < fact_count; ++i) {
        knowledge.facts.push_back(rb::SourcedFact{make_fact(i), static_cast<std::uint64_t>(i)});
    }
    for (std::size_t i = 0; i < rule_count; ++i) {
        rb::HornRule rule;
        rule.premises = {make_fact(i * 3)};
        rule.conclusion = make_rule(i);
        knowledge.rules.push_back(rb::SourcedRule{std::move(rule), static_cast<std::uint64_t>(fact_count + i)});
    }

    const auto build_start = std::chrono::steady_clock::now();
    const rb::RetrievalIndex index(knowledge);
    const auto build_end = std::chrono::steady_clock::now();

    std::vector<std::string> queries;
    queries.reserve(query_count);
    for (std::size_t i = 0; i < query_count; ++i) {
        switch (i % 3) {
            case 0: queries.push_back(make_fact(i % fact_count)); break;
            case 1: queries.push_back(make_rule(i % rule_count)); break;
            default: queries.push_back(make_fact(i * 7 % fact_count)); break;
        }
    }

    std::size_t hits = 0;
    std::size_t total_matches = 0;
    const auto query_start = std::chrono::steady_clock::now();
    for (const auto& query : queries) {
        const auto matches = index.search(query, 5);
        if (!matches.empty()) ++hits;
        total_matches += matches.size();
    }
    const auto query_end = std::chrono::steady_clock::now();

    // Baseline: linear scan substring atas seluruh atom fakta (untuk query yang sama, dibatasi 200 query).
    const std::size_t baseline_queries = query_count < 200 ? query_count : 200;
    std::size_t baseline_matches = 0;
    const auto baseline_start = std::chrono::steady_clock::now();
    for (std::size_t q = 0; q < baseline_queries; ++q) {
        for (const auto& fact : knowledge.facts) {
            if (fact.proposition.find(queries[q]) != std::string::npos) ++baseline_matches;
        }
    }
    const auto baseline_end = std::chrono::steady_clock::now();

    const double build_ms = std::chrono::duration<double, std::milli>(build_end - build_start).count();
    const double query_ns = std::chrono::duration<double, std::nano>(query_end - query_start).count() /
                            static_cast<double>(query_count);
    const double baseline_ns = std::chrono::duration<double, std::nano>(baseline_end - baseline_start).count() /
                               static_cast<double>(baseline_queries);

    std::printf("facts=%zu rules=%zu terms=%zu\n", index.fact_count(), index.rule_count(), index.term_count());
    std::printf("build_ms=%.3f\n", build_ms);
    std::printf("queries=%zu hits=%zu hit_rate=%.4f avg_matches=%.2f\n", query_count, hits,
                static_cast<double>(hits) / static_cast<double>(query_count),
                static_cast<double>(total_matches) / static_cast<double>(query_count));
    std::printf("index_ns_per_query=%.1f\n", query_ns);
    std::printf("linear_scan_ns_per_query=%.1f (baseline %zu query, %zu substring match)\n", baseline_ns,
                baseline_queries, baseline_matches);
    return 0;
}
