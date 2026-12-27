// Evaluasi skala Planner: silsilah rantai N orang (ground Horn rules), semua query ancestor.
// Pemakaian: planner_scale_eval [people]
#include "core/grounded_reasoner.hpp"
#include "core/planner.hpp"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

std::string person(std::size_t i) { return "p:" + std::to_string(i); }

} // namespace

int main(int argc, char** argv) {
    const std::size_t people = argc > 1 ? static_cast<std::size_t>(std::atoll(argv[1])) : 100;

    rb::KnowledgeBase knowledge;
    for (std::size_t i = 0; i + 1 < people; ++i) {
        knowledge.facts.push_back(rb::SourcedFact{
            "parent:" + person(i) + ":" + person(i + 1),
            static_cast<std::uint64_t>(knowledge.facts.size())});
    }
    std::uint64_t next_block = knowledge.facts.size();
    for (std::size_t i = 0; i + 1 < people; ++i) {
        rb::HornRule rule;
        rule.premises = {"parent:" + person(i) + ":" + person(i + 1)};
        rule.conclusion = "ancestor:" + person(i) + ":" + person(i + 1);
        knowledge.rules.push_back(rb::SourcedRule{rule, next_block++});
    }
    for (std::size_t i = 0; i + 2 < people; ++i) {
        for (std::size_t j = i + 2; j < people; ++j) {
            rb::HornRule rule;
            rule.premises = {"parent:" + person(i) + ":" + person(i + 1),
                             "ancestor:" + person(i + 1) + ":" + person(j)};
            rule.conclusion = "ancestor:" + person(i) + ":" + person(j);
            knowledge.rules.push_back(rb::SourcedRule{rule, next_block++});
        }
    }

    const auto build_start = std::chrono::steady_clock::now();
    const rb::Planner planner(knowledge);
    const auto build_end = std::chrono::steady_clock::now();

    std::size_t queries = 0;
    std::size_t success = 0;
    std::size_t total_steps = 0;
    const auto query_start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < people; ++i) {
        for (std::size_t j = i + 1; j < people; ++j) {
            ++queries;
            const auto result = planner.plan("ancestor:" + person(i) + ":" + person(j));
            if (result.success) {
                ++success;
                total_steps += result.steps.size();
            }
        }
    }
    const auto query_end = std::chrono::steady_clock::now();

    const rb::GroundedReasoner reasoner;
    const auto inferred = reasoner.infer(knowledge.facts, knowledge.rules);
    std::size_t derived_ancestor = 0;
    for (const auto& fact : inferred.inference.known_facts) {
        if (fact.starts_with("ancestor:")) ++derived_ancestor;
    }

    const double build_ms = std::chrono::duration<double, std::milli>(build_end - build_start).count();
    const double query_ns = std::chrono::duration<double, std::nano>(query_end - query_start).count() /
                            static_cast<double>(queries);

    std::printf("people=%zu facts=%zu rules=%zu\n", people, knowledge.facts.size(), knowledge.rules.size());
    std::printf("planner_build_ms=%.3f\n", build_ms);
    std::printf("queries=%zu success=%zu accuracy=%.6f total_steps=%zu avg_steps=%.2f\n", queries, success,
                static_cast<double>(success) / static_cast<double>(queries), total_steps,
                static_cast<double>(total_steps) / static_cast<double>(success ? success : 1));
    std::printf("reasoner_derived_ancestor=%zu\n", derived_ancestor);
    std::printf("plan_ns_per_query=%.1f\n", query_ns);
    return 0;
}
