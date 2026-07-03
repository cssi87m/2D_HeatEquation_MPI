#!/usr/bin/env python3
import pathlib
import subprocess

ROOT = pathlib.Path(__file__).resolve().parents[1]

def run(cmd):
    subprocess.run(cmd, cwd=ROOT, check=True)

run(["make"])
run(["./build/heat_seq", "--nx", "16", "--ny", "16", "--steps", "10", "--verify", "1"])
for exe in ["heat_mpi_blocking", "heat_mpi_nonblocking"]:
    run(["mpirun", "-np", "2", f"./build/{exe}",
         "--nx", "31", "--ny", "29", "--steps", "20", "--verify", "1"])
