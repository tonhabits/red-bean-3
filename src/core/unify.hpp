#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace rb {

using Substitution = std::map<std::string, std::string>;

// Atoms are ':'-separated token sequences (e.g. parent:?x:?y).
// A token starting with '?' is a variable; every other token is a ground constant.
[[nodiscard]] std::vector<std::string> split_atom(const std::string& atom);
[[nodiscard]] bool is_variable_token(const std::string& token);
[[nodiscard]] bool atom_has_variable(const std::string& atom);

// Match a pattern atom against a ground atom, extending an existing substitution.
[[nodiscard]] bool unify_atom(const std::string& pattern, const std::string& ground,
                              Substitution& substitution);
[[nodiscard]] std::string substitute_atom(const std::string& atom, const Substitution& substitution);

} // namespace rb
