#include "core/unify.hpp"

namespace rb {

std::vector<std::string> split_atom(const std::string& atom) {
    std::vector<std::string> tokens;
    std::size_t start = 0;
    while (start <= atom.size()) {
        const auto colon = atom.find(':', start);
        const auto end = colon == std::string::npos ? atom.size() : colon;
        tokens.push_back(atom.substr(start, end - start));
        if (colon == std::string::npos) break;
        start = colon + 1;
    }
    return tokens;
}

bool is_variable_token(const std::string& token) {
    return !token.empty() && token.front() == '?';
}

bool atom_has_variable(const std::string& atom) {
    for (const auto& token : split_atom(atom)) {
        if (is_variable_token(token)) return true;
    }
    return false;
}

bool unify_atom(const std::string& pattern, const std::string& ground, Substitution& substitution) {
    const auto pattern_tokens = split_atom(pattern);
    const auto ground_tokens = split_atom(ground);
    if (pattern_tokens.size() != ground_tokens.size()) return false;
    for (std::size_t i = 0; i < pattern_tokens.size(); ++i) {
        const auto& pattern_token = pattern_tokens[i];
        const auto& ground_token = ground_tokens[i];
        if (is_variable_token(pattern_token)) {
            const auto existing = substitution.find(pattern_token);
            if (existing != substitution.end()) {
                if (existing->second != ground_token) return false;
            } else {
                substitution[pattern_token] = ground_token;
            }
        } else if (pattern_token != ground_token) {
            return false;
        }
    }
    return true;
}

std::string substitute_atom(const std::string& atom, const Substitution& substitution) {
    const auto tokens = split_atom(atom);
    std::string result;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (i > 0) result.push_back(':');
        const auto it = substitution.find(tokens[i]);
        result += (is_variable_token(tokens[i]) && it != substitution.end()) ? it->second : tokens[i];
    }
    return result;
}

} // namespace rb
