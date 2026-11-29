#!/usr/bin/env python3
"""
Metrics Engine for PDC Assignment 4 - Question 3
Reads raw_timings.csv, computes Speedup, Efficiency, Cost,
Total Overhead, and Serial Fraction (Amdahl).
Outputs results/metrics.csv and a formatted terminal table.
"""

import csv
from pathlib import Path
from collections import defaultdict
import statistics

RESULTS_DIR = Path(__file__).resolve().parent.parent / "results"
RAW_CSV = RESULTS_DIR / "raw_timings.csv"
METRICS_CSV = RESULTS_DIR / "metrics.csv"


def load_median_times(path):
    """Return dict keyed by (n, p) -> median time_sec."""
    data = defaultdict(list)
    with open(path, newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            n = int(row["n"])
            p = int(row["p"])
            t = float(row["time_sec"])
            data[(n, p)].append(t)

    medians = {}
    for key, times in data.items():
        medians[key] = statistics.median(times)
    return medians


def compute_metrics(medians):
    """
    For every (n, p):
      S  = T_S / T_P
      E  = S / p
      C  = p * T_P
      To = p * T_P - T_S
      f  = (1/S - 1/p) / (1 - 1/p)   (Amdahl serial fraction)
    """
    results = []
    # Collect all n values that have a p=1 measurement (serial baseline)
    ns = sorted({n for (n, p) in medians if p == 1})

    for n in ns:
        T_S = medians.get((n, 1))
        if T_S is None:
            continue
        for p in sorted({pp for (nn, pp) in medians if nn == n}):
            T_P = medians[(n, p)]
            if T_P <= 0:
                continue
            S = T_S / T_P
            E = S / p
            C = p * T_P
            To = p * T_P - T_S
            if p == 1:
                f = 1.0  # by definition fully serial when p=1
            else:
                # Guard against division by zero / numerical issues
                denom = 1.0 - 1.0 / p
                if abs(denom) < 1e-12:
                    f = float("nan")
                else:
                    f = (1.0 / S - 1.0 / p) / denom
                    # Clamp to sensible range
                    f = max(0.0, min(1.0, f))

            results.append({
                "n": n,
                "p": p,
                "T_S": T_S,
                "T_P": T_P,
                "Speedup": S,
                "Efficiency": E,
                "Cost": C,
                "Total_Overhead": To,
                "Serial_Fraction_f": f,
            })
    return results


def estimate_n_for_efficiency(results, target_E=0.6):
    """
    Rough estimate: looking at how efficiency drops with p,
    report for which n the efficiency stays closest to target_E
    when p doubles.
    """
    print("\n--- Bonus: Efficiency scaling observation ---")
    # Group by p
    by_p = defaultdict(list)
    for r in results:
        by_p[r["p"]].append(r)

    for p in sorted(by_p.keys()):
        if p == 1:
            continue
        best = max(by_p[p], key=lambda r: r["Efficiency"])
        print(f"  At p={p}: highest Efficiency={best['Efficiency']:.3f} "
              f"achieved at n={best['n']}")
        if best["Efficiency"] >= target_E:
            print(f"    --> n={best['n']} already maintains E >= {target_E}")
        else:
            # Very rough linear extrapolation in log-n space
            print(f"    --> Larger n (beyond {best['n']}) would be needed "
                  f"to keep E >= {target_E} as p grows.")


def print_table(results):
    print("\n" + "=" * 100)
    print(f"{'n':>12} {'p':>4} {'T_S':>10} {'T_P':>10} {'Speedup':>8} "
          f"{'Eff':>7} {'Cost':>10} {'Overhead':>10} {'f (Amdahl)':>10}")
    print("-" * 100)
    for r in results:
        print(f"{r['n']:12d} {r['p']:4d} {r['T_S']:10.6f} {r['T_P']:10.6f} "
              f"{r['Speedup']:8.3f} {r['Efficiency']:7.3f} {r['Cost']:10.6f} "
              f"{r['Total_Overhead']:10.6f} {r['Serial_Fraction_f']:10.4f}")
    print("=" * 100)


def save_metrics(results, path):
    fieldnames = ["n", "p", "T_S", "T_P", "Speedup", "Efficiency",
                  "Cost", "Total_Overhead", "Serial_Fraction_f"]
    with open(path, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        for r in results:
            # format floats nicely
            row = {k: (f"{v:.8f}" if isinstance(v, float) else v)
                   for k, v in r.items()}
            writer.writerow(row)
    print(f"\nMetrics saved to: {path}")


def main():
    if not RAW_CSV.exists():
        print(f"ERROR: {RAW_CSV} not found. Run main.py first.")
        return

    medians = load_median_times(RAW_CSV)
    results = compute_metrics(medians)
    print_table(results)
    save_metrics(results, METRICS_CSV)
    estimate_n_for_efficiency(results, target_E=0.6)


if __name__ == "__main__":
    main()
