#!/usr/bin/env python3
import pathlib

import matplotlib.pyplot as plt
import pandas as pd

ROOT = pathlib.Path(__file__).resolve().parents[1]
CSV = ROOT / "results/csv/runtime_vs_n.csv"
OUT = ROOT / "results/figures/runtime_vs_n.png"

df = pd.read_csv(CSV)
df = df[df["variant"] == "mpi_nonblocking"]
summary = df.groupby("nx", as_index=False)[["total_time_s", "compute_time_s"]].median()

OUT.parent.mkdir(parents=True, exist_ok=True)
plt.figure(figsize=(8, 5))
plt.plot(summary["nx"], summary["total_time_s"], marker="o", label="total")
plt.plot(summary["nx"], summary["compute_time_s"], marker="s", label="compute")
plt.axhline(120, color="gray", linestyle="--", linewidth=1)
plt.axhline(180, color="gray", linestyle="--", linewidth=1)
plt.xlabel("N")
plt.ylabel("time (s)")
plt.title("Runtime versus grid size")
plt.legend()
plt.tight_layout()
plt.savefig(OUT, dpi=160)
print(f"Wrote {OUT}")
