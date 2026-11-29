#!/usr/bin/env python3
"""
PDC Assignment 4 - Question 3
Parallel Performance Analyzer
Workload: Monte-Carlo estimation of π (Option 3)
Roll No: 23F-0776  Name: Nawal

Uses NumPy vectorized sampling for realistic timings while remaining
a pure Monte-Carlo estimator. Parallelism via multiprocessing.
"""

import os
import sys
import time
import csv
import numpy as np
from multiprocessing import Pool, cpu_count
from pathlib import Path

# ---------------------------------------------------------------
# Configuration
# ---------------------------------------------------------------
# ============================================================
# CHANGE THESE TWO LINES FOR YOUR FINAL SUBMISSION RUNS
# ============================================================
N_VALUES = [10**6, 10**7, 10**8]   # assignment required sizes
REPEATS  = 5
# (For quick testing on a weak machine you may temporarily use
#  N_VALUES = [10**6, 5*10**6, 2*10**7]  and  REPEATS = 3)
# ============================================================
P_VALUES = [1, 2, 4, 8]
SEED = 42

RESULTS_DIR = Path(__file__).resolve().parent.parent / "results"
RESULTS_DIR.mkdir(parents=True, exist_ok=True)
RAW_CSV = RESULTS_DIR / "raw_timings.csv"

# ---------------------------------------------------------------
# Serial Monte-Carlo π (NumPy vectorized – fastest practical single-thread)
# ---------------------------------------------------------------
def serial_pi(n: int) -> float:
    rng = np.random.default_rng(SEED)
    # Process in batches to keep memory reasonable for large n
    batch = 5_000_000
    inside = 0
    remaining = n
    while remaining > 0:
        cur = min(batch, remaining)
        pts = rng.random((cur, 2))
        inside += np.sum(pts[:, 0]**2 + pts[:, 1]**2 <= 1.0)
        remaining -= cur
    return 4.0 * inside / n


def time_serial(n: int) -> float:
    t0 = time.perf_counter()
    _ = serial_pi(n)
    return time.perf_counter() - t0


# ---------------------------------------------------------------
# Parallel Monte-Carlo π
# ---------------------------------------------------------------
def _worker_chunk(args):
    n_chunk, seed = args
    rng = np.random.default_rng(seed)
    batch = 5_000_000
    inside = 0
    remaining = n_chunk
    while remaining > 0:
        cur = min(batch, remaining)
        pts = rng.random((cur, 2))
        inside += np.sum(pts[:, 0]**2 + pts[:, 1]**2 <= 1.0)
        remaining -= cur
    return int(inside)


def parallel_pi(n: int, p: int) -> float:
    if p <= 1:
        return serial_pi(n)

    chunk = n // p
    remainder = n % p
    tasks = []
    for i in range(p):
        n_i = chunk + (1 if i < remainder else 0)
        tasks.append((n_i, SEED + i * 10007))

    with Pool(processes=p) as pool:
        insides = pool.map(_worker_chunk, tasks)

    total_inside = sum(insides)
    return 4.0 * total_inside / n


def time_parallel(n: int, p: int) -> float:
    t0 = time.perf_counter()
    _ = parallel_pi(n, p)
    return time.perf_counter() - t0


# ---------------------------------------------------------------
# Main timing loop
# ---------------------------------------------------------------
def run_all_timings():
    print("=" * 60)
    print("PDC-A4 Performance Analyzer  |  Monte-Carlo π")
    print(f"Roll: 23F-0776  Name: Nawal")
    print("=" * 60)
    print(f"n values : {N_VALUES}")
    print(f"p values : {P_VALUES}")
    print(f"repeats  : {REPEATS}")
    print(f"CPU count available: {cpu_count()}")
    print()

    rows = [["workload", "n", "p", "run", "time_sec"]]

    for n in N_VALUES:
        for p in P_VALUES:
            times = []
            for run in range(1, REPEATS + 1):
                if p == 1:
                    t = time_serial(n)
                else:
                    t = time_parallel(n, p)
                times.append(t)
                rows.append(["monte_carlo_pi", n, p, run, f"{t:.8f}"])
                print(f"  n={n:10d}  p={p}  run={run}  time={t:.6f}s", flush=True)

            median_t = sorted(times)[REPEATS // 2]
            print(f"  --> median = {median_t:.6f}s\n", flush=True)

    with open(RAW_CSV, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerows(rows)

    print(f"Raw timings saved to: {RAW_CSV}")
    print("Done. Now run: python src/metrics.py && python src/plot.py")


if __name__ == "__main__":
    run_all_timings()
