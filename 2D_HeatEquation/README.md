# Parallel 2D Heat Equation with MPI

This directory implements the project described in the two design/report markdown files:

- `heat_seq`: sequential explicit finite-difference solver.
- `heat_mpi_blocking`: 2D Cartesian MPI decomposition with `MPI_Sendrecv` halo exchange.
- `heat_mpi_nonblocking`: 2D Cartesian MPI decomposition with `MPI_Irecv`, `MPI_Isend`, and overlapped interior computation.

The boundary condition is fixed Dirichlet: the top edge is `100`, and the other three edges are `0`. The explicit stencil uses coefficient `r`, which must satisfy `0 <= r <= 0.25`.

## Build

```bash
cd 2D_HeatEquation
make
```

## Example Runs

```bash
./build/heat_seq --nx 128 --ny 128 --steps 200 --verify 1

mpirun -np 4 ./build/heat_mpi_blocking \
  --nx 128 --ny 128 --steps 200 --r 0.2 --verify 1 \
  --output results/csv/correctness_blocking.csv \
  --per-rank-output results/csv/per_rank_blocking.csv

mpirun -np 4 ./build/heat_mpi_nonblocking \
  --nx 128 --ny 128 --steps 200 --r 0.2 --verify 1 \
  --output results/csv/correctness_nonblocking.csv \
  --per-rank-output results/csv/per_rank_nonblocking.csv
```

## Main Options

```text
--nx <int>                 Grid rows
--ny <int>                 Grid columns
--steps <int>              Time steps
--r <float>                Explicit stencil coefficient, default 0.2
--warmup <int>             Warmup runs, not written to CSV
--repeat <int>             Measured repetitions
--verify <0|1>             Compare MPI result with sequential reference
--output <path>            Summary CSV
--per-rank-output <path>   Per-rank timing CSV for MPI runs
--save-final <0|1>         Save final temperature field
--final-output <path>      Final field CSV path
```

## Scripts

```bash
./scripts/run_correctness.sh
./scripts/run_runtime_vs_n.sh 4
./scripts/run_speedup.sh 8
./scripts/run_granularity.sh 4 1024
./scripts/collect_system_info.sh
```

Plotting helpers read the CSV files in `results/csv` and write figures to `results/figures`,
including runtime, per-rank breakdown, speedup, efficiency, and communication overhead.
