#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Offline frametime analysis for KARVEX A/B runs.

Accepts the one-column CSV written by record_frame_times and PresentMon CSV files.
"""

import argparse
import csv
import math
import statistics
import sys

PRESENTMON_COLUMNS = ("MsBetweenPresents", "FrameTime", "msBetweenPresents", "MsBetweenAppStart")


def load(path):
    with open(path, newline="", encoding="utf-8-sig") as handle:
        rows = [row for row in csv.reader(handle) if row]
    if not rows:
        raise ValueError(f"{path}: archivo vacio")
    column = 0
    header = [cell.strip() for cell in rows[0]]
    for name in PRESENTMON_COLUMNS:
        if name in header:
            column = header.index(name)
            rows = rows[1:]
            break
    values = []
    for row in rows:
        try:
            value = float(row[column])
        except (ValueError, IndexError):
            continue
        if math.isfinite(value) and value > 0:
            values.append(value)
    if not values:
        raise ValueError(f"{path}: no hay tiempos de fotograma validos")
    return values


def percentile(ordered, fraction):
    index = max(0, math.ceil(fraction * len(ordered)) - 1)
    return ordered[index]


def summarize(values, target_fps, tolerance=0.05):
    ordered = sorted(values)
    budget = 1000.0 / target_fps
    worst = ordered[-max(1, len(ordered) // 100):]
    over = sum(1 for value in ordered if value > budget * (1 + tolerance))
    return {
        "frames": len(ordered),
        "avg_fps": 1000.0 / statistics.fmean(ordered),
        "median_ms": statistics.median(ordered),
        "p95_ms": percentile(ordered, 0.95),
        "p99_ms": percentile(ordered, 0.99),
        "low1_fps": 1000.0 / statistics.fmean(worst),
        "over_budget": over,
        "over_budget_pct": 100.0 * over / len(ordered),
    }


def aggregate(runs):
    result = {}
    for key in runs[0]:
        samples = [run[key] for run in runs]
        result[key] = (statistics.median(samples), min(samples), max(samples))
    return result


def main(argv=None):
    parser = argparse.ArgumentParser(description="Analisis de frametimes A/B para KARVEX")
    parser.add_argument("--fps", type=float, required=True, help="FPS original del juego (30 o 60)")
    parser.add_argument("--a", nargs="+", required=True, help="CSV de la referencia")
    parser.add_argument("--b", nargs="*", default=[], help="CSV de la candidata")
    parser.add_argument("--skip", type=int, default=0, help="fotogramas iniciales a descartar")
    args = parser.parse_args(argv)
    if args.fps <= 0:
        parser.error("--fps debe ser positivo")

    def group(paths):
        runs = []
        for path in paths:
            values = load(path)[args.skip:]
            if not values:
                raise ValueError(f"{path}: no quedan fotogramas tras --skip")
            runs.append(summarize(values, args.fps))
        return aggregate(runs)

    try:
        a = group(args.a)
        b = group(args.b) if args.b else None
    except (OSError, ValueError) as error:
        print(error, file=sys.stderr)
        return 1

    print(f"Repeticiones: A={len(args.a)} B={len(args.b)}  (mediana [min, max])")
    for key, (mid, low, high) in a.items():
        line = f"{key:16} A {mid:10.2f} [{low:.2f}, {high:.2f}]"
        if b:
            bmid, blow, bhigh = b[key]
            delta = f"{100.0 * (bmid - mid) / mid:+.1f}%" if mid else "n/a"
            line += f"   B {bmid:10.2f} [{blow:.2f}, {bhigh:.2f}]   {delta}"
        print(line)
    if b and min(len(args.a), len(args.b)) < 3:
        print("Aviso: menos de 3 repeticiones por lado; el resultado no es concluyente.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
