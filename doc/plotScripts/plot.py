import argparse
import re
import math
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


def process_set(set_name: str, set_dir: Path, sheet, time_col: str) -> pd.DataFrame:
    print(f"\n SET: {set_name}")
    print(f"[DEBUG] Ordner: {set_dir.resolve()}")

    if not set_dir.exists():
        print(f"[ERROR] Ordner nicht gefunden: {set_dir}")
        return pd.DataFrame()

    files = sorted([p for p in set_dir.iterdir() if p.suffix.lower() in (".xlsx", ".csv")])
    print(f"[DEBUG] Dateien gefunden: {len(files)}")

    rows = []
    for f in files:
        print(f"\n[DEBUG] Verarbeite: {f.name} ({set_name}) ====")
        df = read_table(f, sheet)

        df.columns = [str(c).strip() for c in df.columns]

        if time_col not in df.columns:
            print(f"[ERROR] Spalte '{time_col}' nicht gefunden in {f.name}")
            continue

        times = df[time_col].map(parse_ms).dropna()
        times = times[pd.to_numeric(times, errors="coerce").notna()]

        print(f"[DEBUG] Gültige ms-Werte: {list(times)}")

        if len(times) == 0:
            continue

        rows.append({
            "set": set_name,
            "x_label": f.stem,
            "mean_ms": float(times.mean()),
        })

    df_out = pd.DataFrame(rows)
    if not df_out.empty:
        df_out = df_out.sort_values("x_label", key=lambda c: c.map(sort_key))
    return df_out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data_root", default="messdaten")
    ap.add_argument("--sets", nargs="+",
                    default=["seriell", "omp", "cuda", "mpi1", "mpi4"])
    ap.add_argument("--out", default="plot_multi.png")
    ap.add_argument("--sheet", default=None)
    ap.add_argument("--time_col", default="Aktuell")
    ap.add_argument("--tick_step", type=int, default=200)
    ap.add_argument("--bottom_pad_ms", type=float, default=80.0)
    args = ap.parse_args()


    data_root = Path(args.data_root)
    set_frames = []

    for s in args.sets:
        df = process_set(s, data_root / s, args.sheet, args.time_col)
        set_frames.append(df)

    all_labels = sorted(
        {lbl for df in set_frames for lbl in df["x_label"].tolist()},
        key=sort_key
    )

    if not all_labels:
        print("[ERROR] Keine Daten gefunden")
        return

    plt.figure(figsize=(11, 6))
    x_pos = list(range(len(all_labels)))

    max_y = 0.0

    for df in set_frames:
        if df.empty:
            continue
        name = df["set"].iloc[0]
        mean_map = dict(zip(df["x_label"], df["mean_ms"]))

        y = [mean_map.get(lbl, float("nan")) for lbl in all_labels]
        finite_y = [v for v in y if v == v]
        if finite_y:
            max_y = max(max_y, max(finite_y))

        plt.plot(x_pos, y, "o-", label=name)

    plt.xticks(x_pos, all_labels, rotation=45, ha="right")
    plt.xlabel("Feldgröße (Anzahl Zellen)")
    plt.ylabel("Ø Zeit (ms)")
    plt.title("[NAME] Zeitvergleich verschiedener Implementierungen")
    plt.legend()

    # ===== Y-Achse =====
    ax = plt.gca()
    step = args.tick_step

    top = max(step, math.ceil((max_y * 1.05) / step) * step)
    bottom = -abs(args.bottom_pad_ms)

    ax.set_ylim(bottom, top)
    ax.yaxis.set_major_locator(MultipleLocator(step))
    ax.set_yticks(list(range(0, int(top) + step, step)))

    # Grid
    ax.grid(
        True,
        which="major",
        axis="y",
        linestyle="--",
        linewidth=0.6,
        alpha=1
    )

    out_path = Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    plt.tight_layout()
    plt.savefig(out_path, dpi=200)
    plt.close()

    print(f"\n Plot gespeichert: {out_path.resolve()}")


if __name__ == "__main__":
    main()
