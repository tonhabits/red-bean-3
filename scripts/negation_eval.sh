#!/usr/bin/env bash
# Evaluasi negasi terstratifikasi + agregat count lewat CLI (C04).
# Pemakaian: bash scripts/negation_eval.sh [build/redbean]
set -euo pipefail
cd "$(dirname "$0")/.."
REDBEAN="${1:-build/redbean}"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
VAULT="$WORK/graph.rbn"

"$REDBEAN" vault-init "$VAULT" >/dev/null

add() {
    printf '%s' "$2" >"$WORK/payload.bin"
    "$REDBEAN" vault-add "$VAULT" "$1" 10000 "$WORK/payload.bin" >/dev/null
}

add text "$(printf 'RBFACT1\tedge:n0:n1')"
add text "$(printf 'RBFACT1\tedge:n1:n2')"
add text "$(printf 'RBFACT1\tedge:n2:n3')"
add text "$(printf 'RBFACT1\tedge:n3:n4')"
add text "$(printf 'RBFACT1\tblocked:n2')"
add code "$(printf 'RBRULE1\tedge:?x:?y\tpath:?x:?y')"
add code "$(printf 'RBRULE1\tedge:?x:?y,!blocked:?y\tsafe:?x:?y')"

paths=$("$REDBEAN" count "$VAULT" "path:?x:?y" | tail -n 1 | cut -f2)
safe=$("$REDBEAN" count "$VAULT" "safe:?x:?y" | tail -n 1 | cut -f2)
blocked_rc=0
"$REDBEAN" query "$VAULT" "safe:n1:n2" >/dev/null 2>&1 || blocked_rc=$?

echo "path_count=$paths (harapan 4)"
echo "safe_count=$safe (harapan 3; edge ke n2 diblokir)"
echo "blocked_query_rc=$blocked_rc (harus bukan 0)"
