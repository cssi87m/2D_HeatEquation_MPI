#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
mkdir -p results/logs

{
  date
  echo
  uname -a
  echo
  lscpu || true
  echo
  free -h || true
  echo
  mpirun --version || true
  echo
  mpic++ --version || true
} > results/logs/system_info.txt

echo "Wrote results/logs/system_info.txt"
