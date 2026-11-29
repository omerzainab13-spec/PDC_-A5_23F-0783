#!/usr/bin/env python3
"""
Automated Visualization for PDC Assignment 4 - Question 3
Reads results/metrics.csv and generates five figures.
"""

import csv
from pathlib import Path
from collections import defaultdict
import matplotlib.pyplot as plt
import matplotlib
matplotlib.use("Agg")  # non-interactive backend

RESULTS_DIR = Path(__file__).resolve().parent.parent / "results"
FIGURES_DIR = Path(__file__).resolve().parent.parent / "figures"
METRICS_CSV = RESULTS_DIR / "metrics.csv"
FIGURES_DIR.mkdir(parents=True, exist_ok=True)


def load_metrics(path):
    data = defaultdict(lambda: {"p": [], "T_P": [], "Speedup": [],
                                "Efficiency": [], "Total_Overhead": []})
    with open(path, newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            n = int(row["n"])
            data[n]["p"].append(int(row["p"]))
            data[n]["T_P"].append(float(row["T_P"]))
            data[n]["Speedup"].append(float(row["Speedup"]))
            data[n]["Efficiency"].append(float(row["Efficiency"]))
            data[n]["Total_Overhead"].append(float(row["Total_Overhead"]))
    # sort each series by p
    for n in data:
        order = sorted(range(len(data[n]["p"])), key=lambda i: data[n]["p"][i])
        for key in data[n]:
            data[n][key] = [data[n][key][i] for i in order]
    return data


def plot_time_vs_p(data, outpath):
    plt.figure(figsize=(8, 5))
    for n, series in sorted(data.items()):
        plt.plot(series["p"], series["T_P"], marker="o", label=f"n={n:,}")
    plt.xlabel("Number of processes (p)")
    plt.ylabel("Execution time (seconds)")
    plt.title("Execution Time vs. Number of Processes")
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig(outpath, dpi=150)
    plt.close()
    print(f"Saved: {outpath}")


def plot_speedup_vs_p(data, outpath):
    plt.figure(figsize=(8, 5))
    max_p = 1
    for n, series in sorted(data.items()):
        plt.plot(series["p"], series["Speedup"], marker="o", label=f"n={n:,}")
        max_p = max(max_p, max(series["p"]))
    # Ideal linear speedup
    ideal_p = list(range(1, max_p + 1))
    plt.plot(ideal_p, ideal_p, "k--", linewidth=1.5, label="Ideal linear speedup")
    plt.xlabel("Number of processes (p)")
    plt.ylabel("Speedup S = T_S / T_P")
    plt.title("Speedup vs. Number of Processes")
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig(outpath, dpi=150)
    plt.close()
    print(f"Saved: {outpath}")


def plot_efficiency_vs_p(data, outpath):
    plt.figure(figsize=(8, 5))
    for n, series in sorted(data.items()):
        plt.plot(series["p"], series["Efficiency"], marker="o", label=f"n={n:,}")
    plt.axhline(y=0.6, color="gray", linestyle=":", label="E = 0.6 threshold")
    plt.xlabel("Number of processes (p)")
    plt.ylabel("Efficiency E = S / p")
    plt.title("Efficiency vs. Number of Processes")
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.ylim(0, 1.15)
    plt.tight_layout()
    plt.savefig(outpath, dpi=150)
    plt.close()
    print(f"Saved: {outpath}")


def plot_overhead_vs_p(data, outpath):
    plt.figure(figsize=(8, 5))
    for n, series in sorted(data.items()):
        plt.plot(series["p"], series["Total_Overhead"], marker="o", label=f"n={n:,}")
    plt.xlabel("Number of processes (p)")
    plt.ylabel("Total Overhead T_o = p·T_P − T_S (seconds)")
    plt.title("Total Parallel Overhead vs. Number of Processes")
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig(outpath, dpi=150)
    plt.close()
    print(f"Saved: {outpath}")


def plot_dashboard(data, outpath):
    fig, axes = plt.subplots(2, 2, figsize=(12, 9))
    max_p = 1

    # (i) Time
    ax = axes[0, 0]
    for n, series in sorted(data.items()):
        ax.plot(series["p"], series["T_P"], marker="o", label=f"n={n:,}")
        max_p = max(max_p, max(series["p"]))
    ax.set_xlabel("p")
    ax.set_ylabel("Time (s)")
    ax.set_title("Execution Time vs. p")
    ax.legend(fontsize=8)
    ax.grid(True, alpha=0.3)

    # (ii) Speedup
    ax = axes[0, 1]
    for n, series in sorted(data.items()):
        ax.plot(series["p"], series["Speedup"], marker="o", label=f"n={n:,}")
    ideal_p = list(range(1, max_p + 1))
    ax.plot(ideal_p, ideal_p, "k--", linewidth=1.5, label="Ideal")
    ax.set_xlabel("p")
    ax.set_ylabel("Speedup")
    ax.set_title("Speedup vs. p")
    ax.legend(fontsize=8)
    ax.grid(True, alpha=0.3)

    # (iii) Efficiency
    ax = axes[1, 0]
    for n, series in sorted(data.items()):
        ax.plot(series["p"], series["Efficiency"], marker="o", label=f"n={n:,}")
    ax.axhline(y=0.6, color="gray", linestyle=":")
    ax.set_xlabel("p")
    ax.set_ylabel("Efficiency")
    ax.set_title("Efficiency vs. p")
    ax.legend(fontsize=8)
    ax.grid(True, alpha=0.3)
    ax.set_ylim(0, 1.15)

    # (iv) Overhead
    ax = axes[1, 1]
    for n, series in sorted(data.items()):
        ax.plot(series["p"], series["Total_Overhead"], marker="o", label=f"n={n:,}")
    ax.set_xlabel("p")
    ax.set_ylabel("Overhead (s)")
    ax.set_title("Total Overhead vs. p")
    ax.legend(fontsize=8)
    ax.grid(True, alpha=0.3)

    fig.suptitle("PDC Performance Dashboard – Monte-Carlo π  (23F-0776)", fontsize=13)
    plt.tight_layout(rect=[0, 0, 1, 0.96])
    plt.savefig(outpath, dpi=150)
    plt.close()
    print(f"Saved: {outpath}")


def main():
    if not METRICS_CSV.exists():
        print(f"ERROR: {METRICS_CSV} not found. Run metrics.py first.")
        return

    data = load_metrics(METRICS_CSV)
    plot_time_vs_p(data, FIGURES_DIR / "01_time_vs_p.png")
    plot_speedup_vs_p(data, FIGURES_DIR / "02_speedup_vs_p.png")
    plot_efficiency_vs_p(data, FIGURES_DIR / "03_efficiency_vs_p.png")
    plot_overhead_vs_p(data, FIGURES_DIR / "04_overhead_vs_p.png")
    plot_dashboard(data, FIGURES_DIR / "05_dashboard.png")
    print("\nAll figures generated in figures/")


if __name__ == "__main__":
    main()
