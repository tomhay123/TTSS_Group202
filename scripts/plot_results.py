import os
import sys

try:
    import pandas as pd
    import matplotlib.pyplot as plt
except ImportError as exc:
    print(f"[ERROR] Missing Python package: {exc}")
    print("Install with: pip install pandas matplotlib")
    sys.exit(1)

FIG_DIR = os.path.join("results", "figures")
os.makedirs(FIG_DIR, exist_ok=True)


def aggregate_stats(df: pd.DataFrame, group_cols: list) -> pd.DataFrame:
    agg = df.groupby(group_cols, as_index=False).agg(
        runs=("compute_ms", "count"),
        median_ms=("compute_ms", "median"),
        min_ms=("compute_ms", "min"),
        max_ms=("compute_ms", "max"),
        q25_ms=("compute_ms", lambda s: s.quantile(0.25)),
        q75_ms=("compute_ms", lambda s: s.quantile(0.75)),
        std_ms=("compute_ms", "std"),
        init_ms=("init_ms", "median"),
        cost_ms=("cost_ms", "median"),
    )
    agg["iqr_ms"] = agg["q75_ms"] - agg["q25_ms"]
    return agg


def plot_a1(csv_path: str) -> None:
    if not os.path.exists(csv_path):
        print(f"[SKIP] {csv_path} not found.")
        return

    df = pd.read_csv(csv_path)
    summary = aggregate_stats(df, ["method", "n", "threads", "schedule"])

    seq_base = summary[summary["method"] == "seq"][["n", "median_ms"]].rename(
        columns={"median_ms": "t_seq_ms"}
    )
    summary = summary.merge(seq_base, on="n", how="left")
    summary["speedup"] = summary["t_seq_ms"] / summary["median_ms"]
    summary["efficiency"] = summary["speedup"] / summary["threads"]
    summary.to_csv(os.path.join("results", "summary_a1.csv"), index=False)

    # 1. Speedup vs Threads at largest N
    max_n = summary["n"].max()
    sub = summary[(summary["n"] == max_n) & (summary["method"] != "seq")]
    plt.figure(figsize=(8, 5))
    for method, grp in sub.groupby("method"):
        grp = grp.sort_values("threads")
        plt.plot(grp["threads"], grp["speedup"], marker="o", label=method)
    threads_sorted = sorted(sub["threads"].unique())
    plt.plot(threads_sorted, threads_sorted, "--", color="gray", label="Ideal (S = P)")
    plt.title(f"A1 Dot Product: Speedup vs Threads (N = {max_n:,})")
    plt.xlabel("Threads (P)")
    plt.ylabel("Speedup (T_seq / T_p)")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(FIG_DIR, "a1_speedup_vs_threads.png"), dpi=150)
    plt.close()

    # 2. Efficiency vs Threads at largest N
    plt.figure(figsize=(8, 5))
    for method, grp in sub.groupby("method"):
        grp = grp.sort_values("threads")
        plt.plot(grp["threads"], grp["efficiency"] * 100.0, marker="s", label=method)
    plt.title(f"A1 Dot Product: Efficiency vs Threads (N = {max_n:,})")
    plt.xlabel("Threads (P)")
    plt.ylabel("Efficiency (%)")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(FIG_DIR, "a1_efficiency_vs_threads.png"), dpi=150)
    plt.close()

    # 3. Speedup vs Problem Size N (showing small-N overhead S < 1)
    best_t = 4 if 4 in summary["threads"].values else int(summary["threads"].max())
    sub_n = summary[(summary["threads"] == best_t) & (summary["method"] != "seq")]
    plt.figure(figsize=(8, 5))
    for method, grp in sub_n.groupby("method"):
        grp = grp.sort_values("n")
        plt.plot(grp["n"], grp["speedup"], marker="o", label=method)
    plt.axhline(1.0, linestyle="--", color="red", label="Break-even (S = 1)")
    plt.xscale("log")
    plt.title(f"A1 Dot Product: Speedup vs Data Size N (P = {best_t})")
    plt.xlabel("Vector Length N (log scale)")
    plt.ylabel("Speedup (T_seq / T_p)")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(FIG_DIR, "a1_speedup_vs_size.png"), dpi=150)
    plt.close()
    print("[PLOT] Generated A1 figures and results/summary_a1.csv")


def plot_a2(csv_path: str) -> None:
    if not os.path.exists(csv_path):
        print(f"[SKIP] {csv_path} not found.")
        return

    df = pd.read_csv(csv_path)
    summary = aggregate_stats(df, ["method", "n", "num_bins", "dist", "threads", "schedule"])

    seq_base = summary[summary["method"] == "seq"][["n", "num_bins", "dist", "median_ms"]].rename(
        columns={"median_ms": "t_seq_ms"}
    )
    summary = summary.merge(seq_base, on=["n", "num_bins", "dist"], how="left")
    summary["speedup"] = summary["t_seq_ms"] / summary["median_ms"]
    summary["efficiency"] = summary["speedup"] / summary["threads"]
    summary.to_csv(os.path.join("results", "summary_a2.csv"), index=False)

    # 1. Contention comparison across 4 distributions (N = 20M or max N, B = 256, static)
    target_n = 20000000 if 20000000 in summary["n"].values else int(summary["n"].max())
    target_t = 8 if 8 in summary["threads"].values else int(summary["threads"].max())
    sub_dist = summary[
        (summary["n"] == target_n)
        & (summary["num_bins"] == 256)
        & (summary["schedule"].isin(["static", "serial"]))
        & ((summary["threads"] == target_t) | (summary["method"] == "seq"))
    ]
    if not sub_dist.empty:
        piv = sub_dist.pivot_table(index="dist", columns="method", values="median_ms")
        ax = piv.plot(kind="bar", figsize=(9, 5))
        ax.set_title(f"A2 Histogram: Compute Time Across Distributions (N={target_n:,}, B=256, P={target_t})")
        ax.set_xlabel("Distribution")
        ax.set_ylabel("Median Compute Time (ms)")
        ax.grid(True, axis="y", alpha=0.3)
        plt.xticks(rotation=0)
        plt.tight_layout()
        plt.savefig(os.path.join(FIG_DIR, "a2_distributions_contention.png"), dpi=150)
        plt.close()

    # 2. Speedup vs Threads on Uniform vs Hotspot (N = max N, B = 256)
    max_n = int(summary["n"].max())
    for dist_name in ["uniform", "hotspot"]:
        sub = summary[
            (summary["n"] == max_n)
            & (summary["num_bins"] == 256)
            & (summary["dist"] == dist_name)
            & (summary["schedule"] == "static")
            & (summary["method"] != "seq")
        ]
        if sub.empty:
            continue
        plt.figure(figsize=(8, 5))
        for method, grp in sub.groupby("method"):
            grp = grp.sort_values("threads")
            plt.plot(grp["threads"], grp["speedup"], marker="o", label=method)
        plt.title(f"A2 Histogram Speedup vs Threads ({dist_name}, N={max_n:,}, B=256)")
        plt.xlabel("Threads (P)")
        plt.ylabel("Speedup (T_seq / T_p)")
        plt.grid(True, alpha=0.3)
        plt.legend()
        plt.tight_layout()
        plt.savefig(os.path.join(FIG_DIR, f"a2_speedup_{dist_name}.png"), dpi=150)
        plt.close()

    # 3. Impact of Bin Count B in {4, 16, 256, 4096, 65536} (N = 20M, uniform)
    sub_bins = summary[
        (summary["n"] == target_n)
        & (summary["dist"] == "uniform")
        & (summary["schedule"] == "static")
        & (summary["threads"] == target_t)
        & (summary["method"] != "seq")
    ]
    if not sub_bins.empty:
        plt.figure(figsize=(8, 5))
        for method, grp in sub_bins.groupby("method"):
            grp = grp.sort_values("num_bins")
            plt.plot(grp["num_bins"], grp["median_ms"], marker="o", label=method)
        plt.xscale("log", base=2)
        plt.title(f"A2 Histogram: Compute Time vs Bin Count B (N={target_n:,}, uniform, P={target_t})")
        plt.xlabel("Number of Bins B (log2 scale)")
        plt.ylabel("Median Compute Time (ms)")
        plt.grid(True, alpha=0.3)
        plt.legend()
        plt.tight_layout()
        plt.savefig(os.path.join(FIG_DIR, "a2_bins_scaling.png"), dpi=150)
        plt.close()

    # 4. Schedule comparison (static vs dynamic vs guided)
    sub_sched = summary[
        (summary["n"] == target_n)
        & (summary["num_bins"] == 256)
        & (summary["dist"] == "uniform")
        & (summary["threads"] == target_t)
        & (summary["method"].isin(["omp_local_padded", "omp_reduction"]))
    ]
    if len(sub_sched["schedule"].unique()) > 1:
        piv = sub_sched.pivot_table(index="schedule", columns="method", values="median_ms")
        ax = piv.plot(kind="bar", figsize=(7, 4.5))
        ax.set_title(f"A2 OpenMP Schedule Comparison (N={target_n:,}, B=256, P={target_t})")
        ax.set_xlabel("OMP_SCHEDULE")
        ax.set_ylabel("Median Compute Time (ms)")
        ax.grid(True, axis="y", alpha=0.3)
        plt.xticks(rotation=0)
        plt.tight_layout()
        plt.savefig(os.path.join(FIG_DIR, "a2_schedule_comparison.png"), dpi=150)
        plt.close()

    print("[PLOT] Generated A2 figures and results/summary_a2.csv")


def plot_a2_image(csv_path: str) -> None:
    if not os.path.exists(csv_path):
        print(f"[SKIP] {csv_path} not found.")
        return

    df = pd.read_csv(csv_path)
    agg = df.groupby(["method", "threads"], as_index=False).agg(
        io_ms=("io_ms", "median"),
        compute_ms=("compute_ms", "median"),
    )
    max_t = int(agg["threads"].max())
    sub = agg[(agg["threads"] == max_t) | (agg["method"] == "seq")]

    plt.figure(figsize=(8, 5))
    x = range(len(sub))
    plt.bar(x, sub["io_ms"], label="I/O Time (Disk -> RAM)")
    plt.bar(x, sub["compute_ms"], bottom=sub["io_ms"], label="Compute Time")
    plt.xticks(x, [f"{m}\n(P={t})" for m, t in zip(sub["method"], sub["threads"])], rotation=15)
    plt.ylabel("Median Time (ms)")
    plt.title("A2 PGM Image Benchmark: I/O vs Compute Breakdown")
    plt.grid(True, axis="y", alpha=0.3)
    plt.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(FIG_DIR, "a2_image_io_vs_compute.png"), dpi=150)
    plt.close()
    print("[PLOT] Generated A2 image I/O breakdown figure")


if __name__ == "__main__":
    plot_a1(os.path.join("results", "bench_a1.csv"))
    plot_a2(os.path.join("results", "bench_a2.csv"))
    plot_a2_image(os.path.join("results", "bench_a2_image.csv"))
