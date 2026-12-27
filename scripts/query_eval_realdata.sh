#!/usr/bin/env bash
# Evaluasi end-to-end `redbean query` pada data nyata: 30 pasangan negara -> ibu kota.
# Pemakaian: bash scripts/query_eval_realdata.sh [build/redbean]
set -euo pipefail
cd "$(dirname "$0")/.."
REDBEAN="${1:-build/redbean}"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
VAULT="$WORK/world.rbn"

"$REDBEAN" vault-init "$VAULT" >/dev/null

add() {
    printf '%s' "$2" >"$WORK/payload.bin"
    "$REDBEAN" vault-add "$VAULT" "$1" 10000 "$WORK/payload.bin" >/dev/null
}

PAIRS="indonesia:jakarta jepang:tokyo prancis:paris jerman:berlin inggris:london
italia:roma spanyol:madrid rusia:moscow mesir:kairo india:new-delhi
brazil:brasilia argentina:buenos-aires meksiko:meksiko-city kanada:ottawa
australia:canberra selandia-baru:wellington korea-selatan:seoul tiongkok:beijing
thailand:bangkok vietnam:hanoi filipina:manila malaysia:kuala-lumpur
singapura:singapura arab-saudi:riyadh turki:ankara iran:teheran
swedia:stockholm norwegia:oslo finlandia:helsinki belanda:amsterdam"

for pair in $PAIRS; do
    country="${pair%%:*}"
    city="${pair#*:}"
    add text "$(printf 'RBFACT1\tibu-kota:%s:%s' "$country" "$city")"
    add code "$(printf 'RBRULE1\tibu-kota:%s:%s\tberibukota:%s:%s' "$country" "$city" "$country" "$city")"
done

blocks=$("$REDBEAN" vault-list "$VAULT" | wc -l)
total=0
ok=0
start=$(date +%s%N)

for pair in $PAIRS; do
    country="${pair%%:*}"
    city="${pair#*:}"
    out=$("$REDBEAN" query "$VAULT" "beribukota:$country:$city" 2>&1) && rc=0 || rc=$?
    total=$((total + 1))
    if [[ $rc -eq 0 ]] && grep -q '^INFERRED	yes$' <<<"$out" && grep -q '^PLAN	OK' <<<"$out"; then
        ok=$((ok + 1))
    fi
done

end=$(date +%s%N)
negative_rc=0
"$REDBEAN" query "$VAULT" "beribukota:indonesia:tokyo" >/dev/null 2>&1 || negative_rc=$?

avg_ms=$(awk -v ns="$((end - start))" -v n="$total" 'BEGIN { printf "%.3f", ns / n / 1000000 }')
echo "vault_blocks=$blocks"
echo "queries=$total success=$ok accuracy=$(awk -v o="$ok" -v t="$total" 'BEGIN { printf "%.4f", o / t }')"
echo "negative_rc=$negative_rc (harus bukan 0)"
echo "avg_query_ms=$avg_ms (termasuk startup CLI redbean)"
