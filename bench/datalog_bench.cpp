// Benchmark LogicEngine untuk aturan bervariabel (Datalog) pada rantai N node.
// Pemakaian: datalog_bench [nodes]
#include "core/logic_engine.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    const std::size_t nodes = argc > 1 ? static_cast<std::size_t>(std::atoll(argv[1])) : 30;

    std::vector<std::string> facts;
    for (std::size_t i = 0; i + 1 < nodes; ++i) {
        facts.push_back("edge:n" + std::to_string(i) + ":n" + std::to_string(i + 1));
    }
    const std::vector<rb::HornRule> rules{
        {{"edge:?x:?y"}, "path:?x:?y"},
        {{"edge:?x:?y", "path:?y:?z"}, "path:?x:?z"},
    };

    const rb::LogicEngine engine;
    const auto start = std::chrono::steady_clock::now();
    const auto result = engine.infer(facts, rules, 1000000, 100000);
    const auto end = std::chrono::steady_clock::now();

    std::size_t path_facts = 0;
    for (const auto& fact : result.known_facts) {
        if (fact.starts_with("path:")) ++path_facts;
    }
    const double ms = std::chrono::duration<double, std::milli>(end - start).count();
    const std::size_t expected = nodes * (nodes - 1) / 2;
    std::printf("nodes=%zu facts=%zu known=%zu path=%zu expected_path=%zu\n", nodes, facts.size(),
                result.known_facts.size(), path_facts, expected);
    std::printf("derivations=%zu infer_ms=%.3f limit_reached=%d\n", result.derivations.size(), ms,
                result.limit_reached ? 1 : 0);
    return 0;
}
