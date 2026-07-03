#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

P="${1:?Usage: $0 <processes> <N>}"
N="${2:?Usage: $0 <processes> <N>}"
MPIRUN="${MPIRUN:-mpirun}"
STEPS="${STEPS:-2000}"
REPEAT="${REPEAT:-3}"

mkdir -p results/csv results/logs
make

"$MPIRUN" -np "$P" --hostfile hosts.txt ./build/heat_mpi_nonblocking \
  --nx "$N" --ny "$N" --steps "$STEPS" --r 0.2 \
  --repeat "$REPEAT" \
  --output results/csv/granularity.csv \
  --per-rank-output results/csv/granularity_per_rank.csv
