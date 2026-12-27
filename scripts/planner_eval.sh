#!/usr/bin/env bash
# Evaluasi Planner + query (inference + plan) lewat CLI pada vault silsilah kecil (rantai 6 orang).
# Pemakaian: bash scripts/planner_eval.sh [build/redbean]
set -euo pipefail
cd "$(dirname "$0")/.."
REDBEAN="${1:-build/redbean}"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
VAULT="$WORK/genealogy.rbn"

"$REDBEAN" vault-init "$VAULT" >/dev/null

add() {
    printf '%s' "$2" >"$WORK/payload.bin"
    "$REDBEAN" vault-add "$VAULT" "$1" 10000 "$WORK/payload.bin" >/dev/null
}

N=6
# Fakta: p0 -> p1 -> ... -> p5 (parent).
for ((i = 0; i < N - 1; i++)); do
    add text "$(printf 'RBFACT1\tparent:p%d:p%d' "$i" "$((i + 1))")"
done
# Aturan dasar: parent(X,Y) -> ancestor(X,Y).
for ((i = 0; i < N - 1; i++)); do
    add code "$(printf 'RBRULE1\tparent:p%d:p%d\tancestor:p%d:p%d' "$i" "$((i + 1))" "$i" "$((i + 1))")"
done
# Aturan transisi: parent(X,Y), ancestor(Y,Z) -> ancestor(X,Z).
for ((i = 0; i < N - 1; i++)); do
    for ((j = i + 2; j < N; j++)); do
        add code "$(printf 'RBRULE1\tparent:p%d:p%d,ancestor:p%d:p%d\tancestor:p%d:p%d' \
            "$i" "$((i + 1))" "$((i + 1))" "$j" "$i" "$j")"
    done
done

blocks=$("$REDBEAN" vault-list "$VAULT" | wc -l)
total=0
success=0
total_steps=0
start=$(date +%s%N)

for ((i = 0; i < N; i++)); do
    for ((j = i + 1; j < N; j++)); do
        out=$("$REDBEAN" plan "$VAULT" "ancestor:p$i:p$j" 2>&1) && rc=0 || rc=$?
        total=$((total + 1))
        if [[ $rc -eq 0 ]]; then
            success=$((success + 1))
            s=$(grep -c '^STEP ' <<<"$out" || true)
            total_steps=$((total_steps + s))
        fi
    done
done

end=$(date +%s%N)

query_ok=0
for ((i = 0; i < N; i++)); do
    for ((j = i + 1; j < N; j++)); do
        if q=$("$REDBEAN" query "$VAULT" "ancestor:p$i:p$j" 2>&1) &&
            grep -q '^INFERRED	yes$' <<<"$q" &&
            grep -q '^PLAN	OK' <<<"$q"; then
            query_ok=$((query_ok + 1))
        fi
    done
done

negative="rejected"
if "$REDBEAN" plan "$VAULT" "ancestor:p5:p0" >/dev/null 2>&1; then
    negative="accepted"
fi

avg_ms=$(awk -v ns="$((end - start))" -v n="$total" 'BEGIN { printf "%.3f", ns / n / 1000000 }')
avg_steps=$(awk -v s="$total_steps" -v n="$success" 'BEGIN { printf "%.2f", (n ? s / n : 0) }')

echo "vault_blocks=$blocks"
echo "queries=$total success=$success failure=$((total - success))"
echo "total_steps=$total_steps avg_steps=$avg_steps"
echo "query_agreement=$query_ok/$total (INFERRED=yes dan PLAN=OK)"
echo "negative_goal=$negative"
echo "avg_plan_ms=$avg_ms (termasuk startup CLI redbean)"
