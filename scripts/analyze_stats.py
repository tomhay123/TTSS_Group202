#!/usr/bin/env python3
"""Audit and summarize OpenMP benchmark CSVs (A1 Dot Product & A2 Histogram).

Features:
- Safely reads UTF-8 (with or without BOM) and repairs unquoted
  schedule fields like `dynamic,4096` in memory (without altering raw CSV).
- Audits data integrity: missing values, duplicate run keys, libgomp leaks,
  rel_err <= 1e-9 (A1), verified == 1 (A2), cost_ms & total_ms consistency.
- Computes summary statistics consistent with src/common/stats.hpp
  (linear-interpolation percentiles and population stddev, ddof=0).
- Detects outliers per configuration using the 1.5 * IQR rule (read-only).
- Evaluates Amdahl's Law on bench_a2_image.csv (I/O serial fraction).
- Prints concise Markdown tables to stdout; optionally saves to a file.
"""

from __future__ import annotations

import argparse
import io
import os
import re
import sys
from typing import List, Tuple

import numpy as np
import pandas as pd


DYNAMIC_UNQUOTED_RE = re.compile(r",dynamic,(\d+),")


def read_csv_safe(path: str, expected_cols: int) -> Tuple[pd.DataFrame, int]:
    """Read CSV with UTF-8 BOM handling and in-memory quote fix for dynamic,N."""
    with open(path, "r", encoding="utf-8-sig", errors="replace") as f:
        raw_lines = f.readlines()

    if not raw_lines:
        raise ValueError(f"Empty CSV file: {path}")

    fixed_lines: List[str] = [raw_lines[0]]
    repaired_rows = 0
    bad_rows: List[Tuple[int, int, str]] = []

    for line_no, line in enumerate(raw_lines[1:], start=2):
        stripped = line.rstrip("\r\n")
        if not stripped:
            continue
        # Only quote unquoted dynamic,<chunk> when line exceeds expected_cols
        parts = stripped.split(",")
        if len(parts) == expected_cols + 1 and DYNAMIC_UNQUOTED_RE.search(stripped):
            new_line = DYNAMIC_UNQUOTED_RE.sub(r',"dynamic,\1",', stripped, count=1)
            fixed_lines.append(new_line + "\n")
            repaired_rows += 1
        elif len(parts) != expected_cols:
            # Let pandas handle quoted commas; track suspicious lines if any
            if '"' not in stripped:
                bad_rows.append((line_no, len(parts), stripped))
            fixed_lines.append(stripped + "\n")
        else:
            fixed_lines.append(stripped + "\n")

    if bad_rows:
        sample = "; ".join(f"L{ln} ({cnt} cols)" for ln, cnt, _ in bad_rows[:5])
        raise ValueError(f"Malformed CSV rows in {path}: {sample}")

    df = pd.read_csv(io.StringIO("".join(fixed_lines)))
    if len(df.columns) != expected_cols:
        raise ValueError(
            f"Expected {expected_cols} columns in {path}, got {len(df.columns)}: {list(df.columns)}"
        )
    return df, repaired_rows


def check_libgomp_leak(path: str) -> int:
    with open(path, "r", encoding="utf-8-sig", errors="replace") as f:
        return sum(1 for line in f if "libgomp" in line.lower())


def agg_stats(df: pd.DataFrame, group_cols: List[str], val_col: str = "compute_ms") -> pd.DataFrame:
    """Compute summary stats matching src/common/stats.hpp (ddof=0, linear quantiles)."""
    grouped = df.groupby(group_cols, sort=True)[val_col].agg(
        count="count",
        median="median",
        min="min",
        max="max",
        q1=lambda s: float(np.percentile(s, 25, method="linear")),
        q3=lambda s: float(np.percentile(s, 75, method="linear")),
        mean="mean",
        std=lambda s: float(np.std(s, ddof=0)),
    ).reset_index()
    grouped["iqr"] = grouped["q3"] - grouped["q1"]
    return grouped


def find_outliers_iqr(
    df: pd.DataFrame, group_cols: List[str], val_col: str = "compute_ms"
) -> pd.DataFrame:
    """Return all rows falling outside [Q1 - 1.5*IQR, Q3 + 1.5*IQR] per group."""
    records = []
    for key, grp in df.groupby(group_cols, sort=True):
        vals = grp[val_col].to_numpy(dtype=float)
        q1, q3 = np.percentile(vals, [25, 75], method="linear")
        iqr = q3 - q1
        lo = q1 - 1.5 * iqr
        hi = q3 + 1.5 * iqr
        med = float(np.median(vals))
        mask = (vals < lo) | (vals > hi)
        if np.any(mask):
            key_tuple = key if isinstance(key, tuple) else (key,)
            for _, row in grp.loc[mask].iterrows():
                val = float(row[val_col])
                ratio = val / med if med > 0 else float("inf")
                rec = {col: val_k for col, val_k in zip(group_cols, key_tuple)}
                rec["run"] = int(row["run"])
                rec["value_ms"] = val
                rec["median_ms"] = med
                rec["ratio_vs_med"] = ratio
                records.append(rec)
    if not records:
        return pd.DataFrame()
    return pd.DataFrame(records).sort_values("ratio_vs_med", ascending=False)


def md_table(headers: List[str], rows: List[List[str]], aligns: List[str] | None = None) -> str:
    if aligns is None:
        aligns = ["---"] * len(headers)
    lines = [
        "| " + " | ".join(headers) + " |",
        "| " + " | ".join(aligns) + " |",
    ]
    for r in rows:
        lines.append("| " + " | ".join(r) + " |")
    return "\n".join(lines)


def build_report(results_dir: str) -> str:
    a1_path = os.path.join(results_dir, "bench_a1.csv")
    a2_path = os.path.join(results_dir, "bench_a2.csv")
    img_path = os.path.join(results_dir, "bench_a2_image.csv")

    a1, a1_fix = read_csv_safe(a1_path, expected_cols=11)
    a2, a2_fix = read_csv_safe(a2_path, expected_cols=13)
    img, img_fix = read_csv_safe(img_path, expected_cols=13)

    out: List[str] = []
    out.append("# Phân tích thống kê & kiểm toán thực nghiệm (A1 & A2)")
    out.append("")
    out.append("> Ghi chú: thống kê dùng nội suy tuyến tính và độ lệch chuẩn tổng thể (`ddof=0`) khớp với `src/common/stats.hpp`.")
    out.append("")

    # 1. Data Integrity Audit
    out.append("## 1. Kiểm toán dữ liệu đầu vào")
    audit_rows = []
    for name, path, df, fixed, keys, is_a1 in [
        ("bench_a1.csv", a1_path, a1, a1_fix, ["method", "n", "threads", "schedule", "run"], True),
        ("bench_a2.csv", a2_path, a2, a2_fix, ["method", "n", "num_bins", "dist", "threads", "schedule", "run"], False),
        ("bench_a2_image.csv", img_path, img, img_fix, ["method", "n", "num_bins", "dist", "threads", "schedule", "run"], False),
    ]:
        nulls = int(df.isna().sum().sum())
        dups = int(df.duplicated(subset=keys).sum())
        leaks = check_libgomp_leak(path)
        cost_err = float(np.max(np.abs(df["cost_ms"] - df["compute_ms"] * df["threads"])))
        if is_a1:
            fail_cnt = int((df["rel_err"] > 1e-9).sum())
            verif = f"max rel_err = {df['rel_err'].max():.3e} (fail: {fail_cnt})"
        else:
            fail_cnt = int((df["verified"] != 1).sum())
            tot_err = float(np.max(np.abs(df["total_ms"] - (df["init_ms"] + df["io_ms"] + df["compute_ms"]))))
            verif = f"verified!=1: {fail_cnt}, max tot_err={tot_err:.1e}"
        note = f"sửa in-memory {fixed} dòng" if fixed else "sạch"
        audit_rows.append([
            f"`{name}`", str(len(df)), str(nulls), str(dups),
            str(leaks), f"{cost_err:.1e}", verif, note
        ])
    out.append(md_table(
        ["Tệp", "Số dòng", "Null", "Trùng khóa", "Rò `libgomp`", "Sai số `cost_ms`", "Kiểm chứng", "Ghi chú CSV"],
        audit_rows,
        ["---", "---:", "---:", "---:", "---:", "---:", "---", "---"],
    ))
    out.append("")

    # 2. A1 Summary
    out.append("## 2. Bài A1 — Tích vô hướng (Median `compute_ms`, Speedup & Efficiency)")
    a1_sum = agg_stats(a1, ["n", "method", "threads", "schedule"], "compute_ms")
    seq_a1 = a1_sum[a1_sum["method"] == "seq"][["n", "median"]].rename(columns={"median": "t_seq"})
    a1_sum = a1_sum.merge(seq_a1, on="n", how="left")
    a1_sum["speedup"] = a1_sum["t_seq"] / a1_sum["median"]
    a1_sum["eff_pct"] = (a1_sum["speedup"] / a1_sum["threads"]) * 100.0

    a1_rows = []
    for _, r in a1_sum.sort_values(["n", "method", "threads"]).iterrows():
        a1_rows.append([
            f"{int(r['n']):,}",
            f"`{r['method']}`",
            str(int(r["threads"])),
            f"{r['median']:.3f}",
            f"{r['iqr']:.3f}",
            f"{r['std']:.3f}",
            f"{r['speedup']:.2f}×",
            f"{r['eff_pct']:.1f}%",
        ])
    out.append(md_table(
        ["`N`", "Phương án", "Luồng", "Median (ms)", "IQR (ms)", "Std (`ddof=0`)", "Speedup", "Efficiency"],
        a1_rows,
        ["---:", "---", "---:", "---:", "---:", "---:", "---:", "---:"],
    ))
    out.append("")

    # Highlight A1 init_ms and N=100M, P=4 anomaly if present
    init_100m = a1.loc[a1["n"] == 100_000_000, "init_ms"]
    if not init_100m.empty:
        out.append(f"- Thời gian khởi tạo `init_ms` median tại `N = 100,000,000`: **{init_100m.median():.2f} ms**.")
    anom = a1[(a1["n"] == 100_000_000) & (a1["method"] == "omp_reduction") & (a1["threads"] == 4)].sort_values("run")
    if not anom.empty:
        vals = ", ".join(f"{v:.2f}" for v in anom["compute_ms"].tolist())
        t_seq_100m = float(seq_a1.loc[seq_a1["n"] == 100_000_000, "t_seq"].iloc[0])
        out.append(
            f"- 5 lần chạy `omp_reduction` tại `N=100M, P=4`: `[{vals}]` ms "
            f"(min đạt **{t_seq_100m / anom['compute_ms'].min():.2f}×**, "
            f"median đạt **{t_seq_100m / anom['compute_ms'].median():.2f}×** so với median `seq` {t_seq_100m:.2f} ms)."
        )
    out.append("")

    # 3. A2 Key Comparisons
    out.append("## 3. Bài A2 — So sánh chính (Histogram song song)")
    a2_100m = a2[
        (a2["n"] == 100_000_000)
        & (a2["num_bins"] == 256)
        & (a2["schedule"].isin(["serial", "static"]))
        & ((a2["method"] == "seq") | (a2["threads"] == 8))
    ]
    if not a2_100m.empty:
        out.append("### 3.1. Median `compute_ms` theo 4 phân phối (`N = 100,000,000`, `256` bins, `8T` vs `seq`)")
        piv = a2_100m.groupby(["method", "dist"])["compute_ms"].median().unstack()
        dists = [d for d in ["uniform", "normal", "skewed", "hotspot"] if d in piv.columns]
        rows = []
        for m in piv.index:
            rows.append([f"`{m}`"] + [f"{piv.loc[m, d]:.3f}" if pd.notna(piv.loc[m, d]) else "—" for d in dists])
        out.append(md_table(["Phương án"] + dists, rows, ["---"] + ["---:"] * len(dists)))
        out.append("")

    # False sharing comparison
    fs = a2[
        (a2["n"] == 100_000_000)
        & (a2["num_bins"] == 256)
        & (a2["dist"] == "uniform")
        & (a2["schedule"] == "static")
        & (a2["method"].isin(["omp_local_unpadded", "omp_local_padded"]))
    ]
    if not fs.empty:
        out.append("### 3.2. Tác động padding 64 byte (`N = 100,000,000`, `uniform`, `256` bins, `static`)")
        fpiv = fs.groupby(["threads", "method"])["compute_ms"].median().unstack()
        fs_rows = []
        for t in fpiv.index:
            u = fpiv.loc[t, "omp_local_unpadded"]
            p = fpiv.loc[t, "omp_local_padded"]
            fs_rows.append([str(int(t)), f"{u:.3f}", f"{p:.3f}", f"{u / p:.2f}×"])
        out.append(md_table(
            ["Luồng", "`unpadded` (ms)", "`padded` (ms)", "Tỷ lệ `unpadded / padded`"],
            fs_rows, ["---:", "---:", "---:", "---:"],
        ))
        out.append("")

    # Bin scaling N=20M uniform 8T
    bs = a2[
        (a2["n"] == 20_000_000)
        & (a2["dist"] == "uniform")
        & (a2["schedule"].isin(["serial", "static"]))
        & ((a2["method"] == "seq") | (a2["threads"] == 8))
    ]
    if not bs.empty:
        out.append("### 3.3. Ảnh hưởng số lượng bin (`N = 20,000,000`, `uniform`, `8T` vs `seq`)")
        bpiv = bs.groupby(["num_bins", "method"])["compute_ms"].median().unstack()
        methods = [m for m in ["seq", "omp_atomic", "omp_local_unpadded", "omp_local_padded", "omp_par_reduce", "omp_reduction"] if m in bpiv.columns]
        b_rows = []
        for b in bpiv.index:
            b_rows.append([f"{int(b):,}"] + [f"{bpiv.loc[b, m]:.3f}" if pd.notna(bpiv.loc[b, m]) else "—" for m in methods])
        out.append(md_table(["`num_bins`"] + [f"`{m}`" for m in methods], b_rows, ["---:"] + ["---:"] * len(methods)))
        out.append("")

    # 4. Amdahl's Law on PGM image
    out.append("## 4. Ảnh PGM lớn (`bench_a2_image.csv`) & Định luật Amdahl")
    img_sum = img.groupby(["method", "threads"], sort=True).agg(
        io_med=("io_ms", "median"),
        comp_med=("compute_ms", "median"),
        total_med=("total_ms", "median"),
        comp_iqr=("compute_ms", lambda s: float(np.percentile(s, 75) - np.percentile(s, 25))),
    ).reset_index()

    seq_row = img_sum[img_sum["method"] == "seq"].iloc[0]
    t_seq_io = float(seq_row["io_med"])
    t_seq_comp = float(seq_row["comp_med"])
    t_seq_tot = float(seq_row["total_med"])
    s_frac = t_seq_io / t_seq_tot
    s_max = 1.0 / s_frac

    out.append(
        f"- Chuẩn `seq`: `io_ms = {t_seq_io:.3f} ms`, `compute_ms = {t_seq_comp:.3f} ms`, "
        f"`total_ms = {t_seq_tot:.3f} ms` → tỷ trọng tuần tự I/O `s = {s_frac * 100:.2f}%`, "
        f"trần lý thuyết **`S_max = {s_max:.4f}×`**."
    )
    out.append(
        "- Công thức Amdahl theo số luồng: "
        + ", ".join(f"`P={p}: {1.0 / (s_frac + (1.0 - s_frac) / p):.4f}×`" for p in [1, 2, 4, 8])
        + "."
    )
    out.append("")

    img_rows = []
    for _, r in img_sum[(img_sum["method"] == "seq") | (img_sum["threads"] == 8)].iterrows():
        img_rows.append([
            f"`{r['method']}`",
            str(int(r["threads"])),
            f"{r['io_med']:.3f}",
            f"{r['comp_med']:.3f}",
            f"{r['total_med']:.3f}",
            f"{t_seq_comp / r['comp_med']:.2f}×",
            f"{t_seq_tot / r['total_med']:.3f}×",
            f"{r['io_med'] / r['total_med'] * 100:.2f}%",
        ])
    out.append(md_table(
        ["Phương án", "Luồng", "`io_ms`", "`compute_ms`", "`total_ms`", "Speedup Compute", "Speedup Total", "Tỷ trọng I/O"],
        img_rows,
        ["---", "---:", "---:", "---:", "---:", "---:", "---:", "---:"],
    ))
    out.append("")

    # 5. Outlier audit (1.5 * IQR)
    out.append("## 5. Rà soát Outlier (quy tắc `1.5 × IQR`, giữ nguyên dữ liệu thô)")
    for label, df, cols in [
        ("bench_a1.csv", a1, ["n", "method", "threads", "schedule"]),
        ("bench_a2.csv", a2, ["n", "num_bins", "dist", "method", "threads", "schedule"]),
        ("bench_a2_image.csv", img, ["method", "threads"]),
    ]:
        outs = find_outliers_iqr(df, cols, "compute_ms")
        pct = (len(outs) / len(df) * 100.0) if len(df) else 0.0
        out.append(f"- **`{label}`**: **{len(outs)} / {len(df)}** dòng (`{pct:.1f}%`).")
        if not outs.empty:
            for _, r in outs.head(3).iterrows():
                cfg = ", ".join(f"{c}={r[c]}" for c in cols)
                out.append(
                    f"  - `{cfg}`, run={int(r['run'])}: `{r['value_ms']:.4f} ms` "
                    f"(median `{r['median_ms']:.4f} ms`, gấp `{r['ratio_vs_med']:.2f}×`)"
                )
    out.append("")
    return "\n".join(out)


def main() -> None:
    parser = argparse.ArgumentParser(description="Analyze A1 & A2 OpenMP benchmark CSV files.")
    parser.add_argument("--results-dir", default="results", help="Directory containing bench_*.csv")
    parser.add_argument("--out-md", default="", help="Optional path to save Markdown report")
    args = parser.parse_args()

    # Ensure UTF-8 stdout on Windows PowerShell
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")

    report = build_report(args.results_dir)
    print(report)

    if args.out_md:
        parent = os.path.dirname(args.out_md)
        if parent:
            os.makedirs(parent, exist_ok=True)
        with open(args.out_md, "w", encoding="utf-8") as f:
            f.write(report)
        print(f"\n[OK] Saved Markdown summary to: {args.out_md}")


if __name__ == "__main__":
    main()