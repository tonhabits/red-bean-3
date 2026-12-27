#!/usr/bin/env bash
# Evaluasi Datalog: rule bervariabel (?x,?y,?z) di vault lewat CLI.
# Pemakaian: bash scripts/datalog_eval.sh [build/redbean]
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

N=10
for ((i = 0; i < N - 1; i++)); do
    add text "$(printf 'RBFACT1\tedge:n%d:n%d' "$i" "$((i + 1))")"
done
add code "$(printf 'RBRULE1\tedge:?x:?y\tpath:?x:?y')"
add code "$(printf 'RBRULE1\tedge:?x:?y,path:?y:?z\tpath:?x:?z')"

start=$(date +%s%N)
infer=$("$REDBEAN" knowledge-infer "$VAULT")
end=$(date +%s%N)
derived=$(grep -c '^DERIVED	path:' <<<"$infer" || true)

plan=$("$REDBEAN" plan "$VAULT" "path:n0:n$((N - 1))" | tail -n 1)
query=$("$REDBEAN" query "$VAULT" "path:n0:n$((N - 1))" 2>&1) && qrc=0 || qrc=$?
neg_rc=0
"$REDBEAN" query "$VAULT" "path:n$((N - 1)):n0" >/dev/null 2>&1 || neg_rc=$?

varq=$("$REDBEAN" query "$VAULT" "path:n0:?y" 2>&1) && vrc=0 || vrc=$?
var_count=$(awk -F"\t" '$1 == "MATCH"' <<<"$varq" | wc -l)

echo "variable_query_matches=$var_count (harapan $((N - 1))), rc=$vrc"
ms=$(awk -v ns="$((end - start))" 'BEGIN { printf "%.3f", ns / 1000000 }')
echo "derived_path_facts=$derived (harapan $((N * (N - 1) / 2)))"
echo "knowledge_infer_ms=$ms (termasuk startup CLI)"
echo "plan=$plan"
echo "query_rc=$qrc"
echo "negative_rc=$neg_rc (harus bukan 0)"
