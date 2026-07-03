#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

MAX_P="${1:?Usage: $0 <max_processes>}"
MPIRUN="${MPIRUN:-mpirun}"
N="${N:-4096}"
STEPS="${STEPS:-2000}"
REPEAT="${REPEAT:-3}"

mkdir -p results/csv results/logs
make

./build/heat_seq \
  --nx "$N" --ny "$N" --steps "$STEPS" --r 0.2 \
  --repeat "$REPEAT" --verify 1 \
  --output results/csv/speedup.csv

p=1
while (( p <= MAX_P )); do
  "$MPIRUN" -np "$p" --hostfile hosts.txt ./build/heat_mpi_blocking \
    --nx "$N" --ny "$N" --steps "$STEPS" --r 0.2 \
    --repeat "$REPEAT" --verify 1 \
    --output results/csv/speedup.csv \
    --per-rank-output results/csv/speedup_per_rank.csv
  "$MPIRUN" -np "$p" --hostfile hosts.txt ./build/heat_mpi_nonblocking \
    --nx "$N" --ny "$N" --steps "$STEPS" --r 0.2 \
    --repeat "$REPEAT" --verify 1 \
    --output results/csv/speedup.csv \
    --per-rank-output results/csv/speedup_per_rank.csv
  p=$(( p * 2 ))
done
