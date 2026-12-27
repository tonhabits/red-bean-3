#!/usr/bin/env bash
# Evaluasi `redbean reinforce`: inferensi ditulis balik ke vault sebagai RBFACT1 baru.
# Pemakaian: bash scripts/reinforce_eval.sh [build/redbean]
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
for ((i = 0; i < N - 1; i++)); do
    add text "$(printf 'RBFACT1\tparent:p%d:p%d' "$i" "$((i + 1))")"
done
for ((i = 0; i < N - 1; i++)); do
    add code "$(printf 'RBRULE1\tparent:p%d:p%d\tancestor:p%d:p%d' "$i" "$((i + 1))" "$i" "$((i + 1))")"
done
for ((i = 0; i < N - 1; i++)); do
    for ((j = i + 2; j < N; j++)); do
        add code "$(printf 'RBRULE1\tparent:p%d:p%d,ancestor:p%d:p%d\tancestor:p%d:p%d' \
            "$i" "$((i + 1))" "$((i + 1))" "$j" "$i" "$j")"
    done
done

blocks_before=$("$REDBEAN" vault-list "$VAULT" | wc -l)
plan_before=$("$REDBEAN" plan "$VAULT" "ancestor:p0:p5" | tail -n 1)

first=$("$REDBEAN" reinforce "$VAULT")
second=$("$REDBEAN" reinforce "$VAULT")

blocks_after=$("$REDBEAN" vault-list "$VAULT" | wc -l)
plan_after=$("$REDBEAN" plan "$VAULT" "ancestor:p0:p5" | tail -n 1)
verify=$("$REDBEAN" vault-verify "$VAULT")

echo "blocks_before=$blocks_before blocks_after=$blocks_after"
echo "first_reinforce=$(head -n 1 <<<"$first" | tr '\t' ' ')"
echo "second_reinforce=$(head -n 1 <<<"$second" | tr '\t' ' ')"
echo "plan_before=$plan_before"
echo "plan_after=$plan_after"
echo "verify=$verify"
