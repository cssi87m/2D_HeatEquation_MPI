#!/usr/bin/env python3
import pathlib

import matplotlib.pyplot as plt
import pandas as pd

ROOT = pathlib.Path(__file__).resolve().parents[1]
CSV = ROOT / "results/csv/speedup.csv"
OUT = ROOT / "results/figures/speedup.png"

df = pd.read_csv(CSV)
seq_time = df[df["variant"] == "seq"]["total_time_s"].median()
mpi = df[df["variant"].str.startswith("mpi_")].copy()
summary = mpi.groupby(["variant", "processes"], as_index=False)["total_time_s"].median()
summary["speedup"] = seq_time / summary["total_time_s"]

OUT.parent.mkdir(parents=True, exist_ok=True)
plt.figure(figsize=(8, 5))
for variant, group in summary.groupby("variant"):
    plt.plot(group["processes"], group["speedup"], marker="o", label=variant)
plt.plot(sorted(summary["processes"].unique()), sorted(summary["processes"].unique()),
         color="gray", linestyle="--", linewidth=1, label="ideal")
plt.xlabel("processes")
plt.ylabel("speedup")
plt.title("Speedup")
plt.legend()
plt.tight_layout()
plt.savefig(OUT, dpi=160)
print(f"Wrote {OUT}")
