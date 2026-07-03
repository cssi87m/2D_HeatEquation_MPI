#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

MPIRUN="${MPIRUN:-mpirun}"
mkdir -p results/csv results/logs
make

SUMMARY="results/csv/correctness.csv"
PER_RANK="results/csv/correctness_per_rank.csv"

tests=(
  "16 16 10 1 2 4"
  "31 29 20 2 3 6"
  "64 64 100 4 8"
  "127 131 50 6 12"
  "256 256 500 4 8 12"
)

./build/heat_seq --nx 16 --ny 16 --steps 10 --verify 1 --output "$SUMMARY"

for item in "${tests[@]}"; do
  read -r nx ny steps p1 p2 p3 <<< "$item"
  for p in "$p1" "$p2" "$p3"; do
    if (( p > nx * ny )); then
      continue
    fi
    "$MPIRUN" -np "$p" --hostfile hosts.txt ./build/heat_mpi_blocking \
      --nx "$nx" --ny "$ny" --steps "$steps" --r 0.2 --verify 1 \
      --output "$SUMMARY" --per-rank-output "$PER_RANK"
    "$MPIRUN" -np "$p" ./build/heat_mpi_nonblocking \
      --nx "$nx" --ny "$ny" --steps "$steps" --r 0.2 --verify 1 \
      --output "$SUMMARY" --per-rank-output "$PER_RANK"
  done
done
