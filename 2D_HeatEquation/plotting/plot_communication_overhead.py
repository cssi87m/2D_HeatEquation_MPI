#!/usr/bin/env python3
import pathlib

import matplotlib.pyplot as plt
import pandas as pd

ROOT = pathlib.Path(__file__).resolve().parents[1]
CSV = ROOT / "results/csv/speedup.csv"
OUT = ROOT / "results/figures/communication_overhead.png"

df = pd.read_csv(CSV)
mpi = df[df["variant"].str.startswith("mpi_")].copy()
mpi["communication_fraction"] = mpi["comm_wait_time_s"] / mpi["total_time_s"]
summary = mpi.groupby(["variant", "processes"], as_index=False)["communication_fraction"].median()

OUT.parent.mkdir(parents=True, exist_ok=True)
plt.figure(figsize=(8, 5))
for variant, group in summary.groupby("variant"):
    plt.plot(group["processes"], group["communication_fraction"], marker="o", label=variant)
plt.xlabel("processes")
plt.ylabel("communication / total")
plt.title("Communication overhead")
plt.legend()
plt.tight_layout()
plt.savefig(OUT, dpi=160)
print(f"Wrote {OUT}")
