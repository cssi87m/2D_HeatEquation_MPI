#!/usr/bin/env python3
import pathlib

import matplotlib.pyplot as plt
import pandas as pd

ROOT = pathlib.Path(__file__).resolve().parents[1]
CSV = ROOT / "results/csv/speedup.csv"
OUT = ROOT / "results/figures/efficiency.png"

df = pd.read_csv(CSV)
seq_time = df[df["variant"] == "seq"]["total_time_s"].median()
mpi = df[df["variant"].str.startswith("mpi_")].copy()
summary = mpi.groupby(["variant", "processes"], as_index=False)["total_time_s"].median()
summary["efficiency"] = seq_time / (summary["total_time_s"] * summary["processes"])

OUT.parent.mkdir(parents=True, exist_ok=True)
plt.figure(figsize=(8, 5))
for variant, group in summary.groupby("variant"):
    plt.plot(group["processes"], group["efficiency"], marker="o", label=variant)
plt.xlabel("processes")
plt.ylabel("efficiency")
plt.title("Parallel efficiency")
plt.legend()
plt.tight_layout()
plt.savefig(OUT, dpi=160)
print(f"Wrote {OUT}")
