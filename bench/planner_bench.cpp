// Benchmark in-process Planner: rantai N aturan + latensi per plan.
// Pemakaian: planner_bench [chain-length] [iterations]
#include "core/planner.hpp"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

int main(int argc, char** argv) {
    const std::size_t chain = argc > 1 ? static_cast<std::size_t>(std::atoll(argv[1])) : 200;
    const std::size_t iterations = argc > 2 ? static_cast<std::size_t>(std::atoll(argv[2])) : 1000;

    rb::KnowledgeBase knowledge;
    knowledge.facts.push_back(rb::SourcedFact{"p:0", 0});
    for (std::size_t i = 0; i < chain; ++i) {
        rb::HornRule rule;
        rule.premises = {"p:" + std::to_string(i)};
        rule.conclusion = "p:" + std::to_string(i + 1);
        knowledge.rules.push_back(rb::SourcedRule{rule, static_cast<std::uint64_t>(i + 1)});
    }

    const rb::Planner planner(knowledge);
    const std::string goal = "p:" + std::to_string(chain);

    std::size_t plan_steps = 0;
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < iterations; ++i) {
        const auto result = planner.plan(goal);
        if (result.success) plan_steps = result.steps.size();
    }
    const auto end = std::chrono::steady_clock::now();

    const double ns = std::chrono::duration<double, std::nano>(end - start).count() /
                      static_cast<double>(iterations);
    std::printf("chain=%zu iterations=%zu steps=%zu\n", chain, iterations, plan_steps);
    std::printf("plan_ns_per_call=%.1f\n", ns);
    return 0;
}
