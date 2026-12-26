#!/usr/bin/env bash
# Retrieval index benchmark over a real-data vault (C04).
# Pemakaian: bash scripts/retrieval_bench.sh [path-ke-redbean]
set -euo pipefail
cd "$(dirname "$0")/.."
REDBEAN="${1:-build/redbean}"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
VAULT="$WORK/data.rbn"

"$REDBEAN" vault-init "$VAULT" >/dev/null

add_block() {
    local kind="$1" modality="$2" payload="$3"
    printf '%s' "$payload" >"$WORK/payload.bin"
    "$REDBEAN" vault-add "$VAULT" "$modality" 10000 "$WORK/payload.bin" >/dev/null
}

# 30 pasangan negara:ibu kota (data nyata).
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
    add_block fact text "$(printf 'RBFACT1\tibu-kota:%s:%s' "$country" "$city")"
    add_block rule code "$(printf 'RBRULE1\tnegara:%s\tberibukota:%s:%s' "$country" "$country" "$city")"
done

# Query set: nama kota dan nama negara.
QUERIES="$WORK/queries.txt"
: >"$QUERIES"
for pair in $PAIRS; do
    echo "${pair#*:}" >>"$QUERIES"
    echo "${pair%%:*}" >>"$QUERIES"
done

total=0
hits=0
total_ns=0

while IFS= read -r query; do
    start=$(date +%s%N)
    out=$("$REDBEAN" retrieve "$VAULT" "$query" 5)
    end=$(date +%s%N)
    total_ns=$((total_ns + end - start))
    total=$((total + 1))
    if awk -F'\t' -v q="$query" '$2 == "fact" && index($4, q) > 0 { found = 1 } END { exit !found }' <<<"$out"; then
        hits=$((hits + 1))
    fi
done <"$QUERIES"

avg_ms=$(awk -v ns="$total_ns" -v n="$total" 'BEGIN { printf "%.3f", ns / n / 1000000 }')
echo "vault_blocks=$("$REDBEAN" vault-list "$VAULT" | wc -l)"
echo "queries=$total hits=$hits hit_rate=$(awk -v h="$hits" -v t="$total" 'BEGIN { printf "%.4f", h / t }')"
echo "avg_query_ms=$avg_ms (termasuk startup proses redbean)"
