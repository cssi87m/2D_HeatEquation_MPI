#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

P="${1:?Usage: $0 <processes>}"
MPIRUN="${MPIRUN:-mpirun}"
STEPS="${STEPS:-2000}"
REPEAT="${REPEAT:-3}"
NS="${NS:-512 768 1024 1536 2048 3072 4096}"

mkdir -p results/csv results/logs
make

for n in $NS; do
  "$MPIRUN" -np "$P" --hostfile hosts.txt ./build/heat_mpi_nonblocking \
    --nx "$n" --ny "$n" --steps "$STEPS" --r 0.2 \
    --repeat "$REPEAT" \
    --output results/csv/runtime_vs_n.csv \
    --per-rank-output results/csv/runtime_vs_n_per_rank.csv
done
