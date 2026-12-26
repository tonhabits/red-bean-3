#include "core/retrieval_index.hpp"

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

} // namespace

int main() {
    rb::KnowledgeBase knowledge;
    knowledge.facts = {
        {"bird:tweety", 0},
        {"small:tweety", 1},
        {"cat:tom", 2},
        {"can-fly:tweety", 5},
    };
    knowledge.rules = {
        {rb::HornRule{{"bird:tweety"}, "can-fly:tweety"}, 3},
        {rb::HornRule{{"cat:tom", "small:tweety"}, "owl-like:tweety"}, 4},
    };

    const rb::RetrievalIndex index(knowledge);
    check(index.fact_count() == 4, "index/fact-count");
    check(index.rule_count() == 2, "index/rule-count");
    check(index.term_count() == 9, "index/term-count");

    // Exact atom match wins.
    const auto exact = index.search("bird:tweety");
    check(!exact.empty(), "search/exact-nonempty");
    check(exact.size() >= 1 && exact.front().atom == "bird:tweety" && exact.front().score == 1020,
          "search/exact-first");
    check(exact.size() >= 1 && exact.front().block_index == 0 && !exact.front().is_rule,
          "search/exact-metadata");

    // Token query returns fact + rules sharing the token, deterministically ordered.
    const auto tweety = index.search("tweety");
    check(tweety.size() == 5, "search/token-count");
    check(tweety.front().block_index == 0, "search/token-order");
    check(tweety[2].is_rule && tweety[2].block_index == 3, "search/rules-included");

    // Tokenization ignores separators and case.
    const auto upper = index.search("TWEETY");
    check(upper.size() == tweety.size(), "search/case-insensitive");
    const auto dashed = index.search("can_fly");
    check(!dashed.empty() && dashed.front().atom == "can-fly:tweety", "search/separator-insensitive");

    // Premise tokens are searchable for rules.
    const auto premise = index.search("owl-like");
    check(premise.size() == 1 && premise.front().is_rule && premise.front().block_index == 4,
          "search/premise-rule");

    // Limit is respected; empty/unknown queries return nothing.
    check(index.search("tweety", 2).size() == 2, "search/limit");
    check(index.search("").empty(), "search/empty-query");
    check(index.search("zebra").empty(), "search/no-match");

    // Two indices over the same data are deterministic.
    const rb::RetrievalIndex copy(knowledge);
    const auto a = index.search("tweety");
    const auto b = copy.search("tweety");
    check(a.size() == b.size(), "search/determinism-size");
    bool same = a.size() == b.size();
    for (std::size_t i = 0; same && i < a.size(); ++i) {
        same = a[i].block_index == b[i].block_index && a[i].score == b[i].score &&
               a[i].is_rule == b[i].is_rule && a[i].atom == b[i].atom;
    }
    check(same, "search/determinism");

    if (failures == 0) std::printf("OK retrieval_index\n");
    return failures == 0 ? 0 : 1;
}
