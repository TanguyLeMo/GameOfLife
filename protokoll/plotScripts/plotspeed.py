import argparse
import re
from pathlib import Path

import pandas as pd
import matplotlib.pyplot as plt
from matplotlib.ticker import MultipleLocator


def parse_ms(value) -> float:
    if pd.isna(value):
        return float("nan")
    s = str(value).strip().lower()
    m = re.search(r"(\d+(?:[.,]\d+)?)", s)
    if not m:
        return float("nan")
    return float(m.group(1).replace(",", "."))


def read_table(path: Path, sheet=None) -> pd.DataFrame:
    print(f"[DEBUG] Lese Datei: {path}")
    if path.suffix.lower() == ".csv":
        df = pd.read_csv(path)
    else:
        df = pd.read_excel(path, sheet_name=sheet if sheet is not None else 0)
    print(f"[DEBUG]   Spalten: {list(df.columns)} | Zeilen: {len(df)}")
    return df


def sort_key(label: str):
    m = re.fullmatch(r"\s*(\d+)\s*[xX]\s*(\d+)\s*", label)
    if m:
        return (0, int(m.group(1)), int(m.group(2)))
    m2 = re.search(r"\d+", label)
    if m2:
        return (1, int(m2.group(0)), label)
    return (2, label)


def process_set(set_dir: Path, sheet, time_col: str) -> pd.DataFrame:
    cols = ["x_label", "mean_ms"]

    if not set_dir.exists():
        print(f"Ordner nicht gefunden: {set_dir}")
        return pd.DataFrame(columns=cols)

    files = sorted([p for p in set_dir.iterdir() if p.suffix.lower() in (".xlsx", ".csv")])

    rows = []
    for f in files:
        df = read_table(f, sheet)
        df.columns = [str(c).strip() for c in df.columns]

        if time_col not in df.columns:
            continue

        times = df[time_col].map(parse_ms).dropna()
        times = times[pd.to_numeric(times, errors="coerce").notna()]

        if len(times) == 0:
            continue

        rows.append({
            "x_label": f.stem,
            "mean_ms": float(times.mean()),
        })

    out = pd.DataFrame(rows, columns=cols)
    if not out.empty:
        out = out.sort_values("x_label", key=lambda c: c.map(sort_key))
    return out


def main():
    ap = argparse.ArgumentParser(description="Kaskadierter Speedup: seriell→omp und omp→cuda")
    ap.add_argument("--data_root", default="messdaten")
    ap.add_argument("--sheet", default=None)
    ap.add_argument("--time_col", default="Aktuell")
    ap.add_argument("--out", default="speedup_chain.png")
    ap.add_argument("--grid_alpha", type=float, default=0.18)
    args = ap.parse_args()

    root = Path(args.data_root)

    df_ser = process_set(root / "seriell", args.sheet, args.time_col)
    df_omp = process_set(root / "omp", args.sheet, args.time_col)
    df_cuda = process_set(root / "cuda", args.sheet, args.time_col)

    df = (
        df_ser.rename(columns={"mean_ms": "t_ser"})
        .merge(df_omp.rename(columns={"mean_ms": "t_omp"}), on="x_label", how="outer")
        .merge(df_cuda.rename(columns={"mean_ms": "t_cuda"}), on="x_label", how="outer")
    )

    df = df.sort_values("x_label", key=lambda c: c.map(sort_key)).reset_index(drop=True)

    df["S_ser_to_omp"] = df["t_ser"] / df["t_omp"]
    df["S_omp_to_cuda"] = df["t_omp"] / df["t_cuda"]

    x = list(range(len(df)))

    plt.figure(figsize=(11, 6))
    plt.plot(x, df["S_ser_to_omp"], "o-", label="seriell → omp")
    plt.plot(x, df["S_omp_to_cuda"], "o-", label="omp → cuda")

    plt.axhline(1.0, linestyle="--", alpha=0.5)
    plt.axhline(12.0, linestyle="--", alpha=0.5)

    plt.xticks(x, df["x_label"], rotation=45, ha="right")
    plt.xlabel("Feldgröße (Anzahl Zellen)")
    plt.ylabel("Speedup")
    plt.title("[NAME] Kaskadierter Speedup: seriell→omp und omp→cuda")
    plt.legend()

    ax = plt.gca()


    ax.yaxis.set_major_locator(MultipleLocator(1))

    # Start bei 0 (kein negativer Speedup)
    ax.set_ylim(bottom=0)

    # Grid
    ax.grid(True, axis="y", linestyle="--", linewidth=0.6, alpha=args.grid_alpha)

    out_path = Path(args.out)
    plt.tight_layout()
    plt.savefig(out_path, dpi=200)
    plt.close()

    print(f"\n Speedup-Plot gespeichert: {out_path.resolve()}")


if __name__ == "__main__":
    main()
