#!/usr/bin/env python3
import pathlib

import matplotlib.pyplot as plt
import pandas as pd

ROOT = pathlib.Path(__file__).resolve().parents[1]
CSV = ROOT / "results/csv/granularity_per_rank.csv"
OUT = ROOT / "results/figures/per_rank_breakdown.png"

df = pd.read_csv(CSV)
run_id = df["run_id"].iloc[-1]
df = df[df["run_id"] == run_id].sort_values("rank")

OUT.parent.mkdir(parents=True, exist_ok=True)
plt.figure(figsize=(10, 5))
plt.bar(df["rank"], df["compute_time_s"], label="compute")
plt.bar(df["rank"], df["comm_wait_time_s"], bottom=df["compute_time_s"], label="communication/wait")
plt.axhline(df["total_time_s"].max(), color="black", linewidth=1, label="max total")
plt.xlabel("rank")
plt.ylabel("time (s)")
plt.title("Per-rank timing breakdown")
plt.legend()
plt.tight_layout()
plt.savefig(OUT, dpi=160)
print(f"Wrote {OUT}")
