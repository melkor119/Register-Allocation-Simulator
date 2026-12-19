"""C++ simülatörünün ürettiği CSV'lerden grafik ve özet tablo üretir.

Kullanım:
    python scripts/plot_results.py [results]

Girdi:  results/large.csv, results/small.csv  (regalloc large / small çıktısı)
Çıktı:  results/plots/*.png ve results/summary.md
Gerekli: matplotlib (pip install matplotlib)
"""

from __future__ import annotations

import csv
import math
import sys
from collections import defaultdict
from pathlib import Path
from statistics import mean

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

# Her algoritmanın rengi ve işareti sabittir (renk sıraya değil varlığa bağlı).
STYLE = {
    "linear_scan":          ("#257de0", "o", "Linear Scan"),
    "linear_scan_knapsack": ("#f47230", "s", "Linear Scan + Knapsack"),
    "welsh_powell":         ("#00b894", "^", "Welsh-Powell"),
    "backtracking":         ("#f2a600", "D", "Backtracking (optimal)"),
}
INK, INK2, GRID = "#191919", "#666666", "#e6e6e6"

plt.rcParams.update({
    "figure.dpi": 110, "savefig.dpi": 140, "font.size": 10,
    "axes.edgecolor": INK2, "axes.labelcolor": INK2, "axes.titlecolor": INK,
    "xtick.color": INK2, "ytick.color": INK2, "axes.grid": True,
    "grid.color": GRID, "grid.linewidth": 0.8, "axes.spines.top": False,
    "axes.spines.right": False, "legend.frameon": False,
    "legend.labelcolor": INK,
})


def _load(path: Path) -> list[dict]:
    with path.open(encoding="utf-8") as f:
        return list(csv.DictReader(f))


def _series(rows, k, metric, experiment="large"):
    """{algoritma: [(n, ortalama metrik)]} — tohumlar üzerinden ortalama."""
    acc = defaultdict(lambda: defaultdict(list))
    for r in rows:
        if r["experiment"] == experiment and r["k"] == str(k):
            acc[r["algorithm"]][int(r["n"])].append(float(r[metric]))
    return {alg: sorted((n, mean(v)) for n, v in by_n.items()) for alg, by_n in acc.items()}


def _plot_lines(ax, series, logx=True, logy=True, label_ends=True):
    for alg in STYLE:
        if alg not in series:
            continue
        color, marker, label = STYLE[alg]
        xs, ys = zip(*series[alg])
        ax.plot(xs, ys, color=color, marker=marker, markersize=6, linewidth=2,
                label=label, markeredgecolor="white", markeredgewidth=1)
    if logx:
        ax.set_xscale("log")
    if logy:
        ax.set_yscale("symlog" if any(y == 0 for s in series.values() for _, y in s) else "log")


def _finish(fig, ax_for_legend, path: Path, title: str):
    # Lejant tüm panellerden toplanır (bazı yöntemler her panelde yoktur).
    handles, labels = [], []
    for ax in fig.axes:
        for h, lab in zip(*ax.get_legend_handles_labels()):
            if lab not in labels:
                handles.append(h)
                labels.append(lab)
    order = [st[2] for st in STYLE.values()]
    pairs = sorted(zip(handles, labels),
                   key=lambda p: order.index(p[1]) if p[1] in order else len(order))
    handles, labels = [list(x) for x in zip(*pairs)]
    fig.legend(handles, labels, loc="upper center", ncol=len(labels),
               bbox_to_anchor=(0.5, 0.95))
    fig.suptitle(title, color=INK, fontsize=12, x=0.01, ha="left", y=0.99)
    fig.tight_layout(rect=(0, 0, 1, 0.89))
    fig.savefig(path)
    plt.close(fig)
    return path


def _panels(rows, metric, ks, ylabel, title, path, logy=True):
    fig, axes = plt.subplots(1, len(ks), figsize=(4.6 * len(ks), 4.0), sharey=True)
    axes = [axes] if len(ks) == 1 else list(axes)
    for ax, k in zip(axes, ks):
        _plot_lines(ax, _series(rows, k, metric), logy=logy)
        ax.set_title(f"k = {'sınırsız' if k == 'inf' else k}", fontsize=10)
        ax.set_xlabel("değişken (aralık) sayısı n")
    axes[0].set_ylabel(ylabel)
    return _finish(fig, axes[0], path, title)


def plot_large(rows, out: Path) -> list[Path]:
    paths = [
        _panels(rows, "time_ms", ["inf", 8, 16], "süre (ms, log)",
                "Çalışma süresi — Welsh-Powell'e çakışma grafiği kurulumu dahil",
                out / "time.png"),
        _panels(rows, "peak_kb", ["inf", 8, 16], "tepe ek bellek (KB, log)",
                "Bellek kullanımı (heap tepe değeri, girdi hariç)", out / "memory.png"),
        _panels(rows, "spill_count", [8, 16], "spill edilen değişken (log)",
                "Spill sayısı", out / "spill_count.png"),
        _panels(rows, "spill_cost", [8, 16], "toplam spill maliyeti (log)",
                "Spill maliyeti (kullanım × 10^döngü derinliği)", out / "spill_cost.png"),
    ]

    # Sınırsız register: kaç register gerekti? Alt sınır = en yüksek register baskısı.
    fig, ax = plt.subplots(figsize=(7.5, 4.2))
    series = _series(rows, "inf", "registers_used")
    _plot_lines(ax, series, logy=False)
    lb = _series(rows, "inf", "max_pressure")
    xs, ys = zip(*next(iter(lb.values())))
    ax.plot(xs, ys, color=INK2, linestyle="--", linewidth=1.5,
            label="alt sınır (en yüksek baskı)")
    ax.set_xlabel("değişken (aralık) sayısı n")
    ax.set_ylabel("kullanılan register")
    paths.append(_finish(fig, ax, out / "registers_unlimited.png",
                         "Spill olmadan gereken register sayısı (k sınırsız)"))
    return paths


def plot_small(rows, out: Path) -> list[Path]:
    paths = []
    ks = sorted({r["k"] for r in rows if r["k"] != "inf"}, key=int)

    # Kalite: açgözlü maliyet / optimal maliyet (yalnızca optimalliği kanıtlanmış örnekler).
    fig, axes = plt.subplots(1, len(ks), figsize=(4.8 * len(ks), 4.0), sharey=True)
    axes = [axes] if len(ks) == 1 else list(axes)
    for ax, k in zip(axes, ks):
        ratio = _quality_ratio(rows, k)
        _plot_lines(ax, ratio, logy=False, logx=False)
        ax.axhline(1.0, color=INK2, linestyle="--", linewidth=1.2)
        ax.set_yscale("log")
        ax.set_title(f"k = {k}", fontsize=10)
        ax.set_xlabel("değişken sayısı n")
        _int_ticks(ax, rows)
    axes[0].set_ylabel("spill maliyeti / optimal (log; 1 = optimal)")
    paths.append(_finish(fig, axes[0], out / "quality_vs_optimal.png",
                         "Açgözlü yöntemlerin optimal çözüme uzaklığı (küçük örnekler)"))

    # Backtracking'in üstel süresi.
    fig, ax = plt.subplots(figsize=(7.5, 4.2))
    series = _series(rows, ks[0], "time_ms", experiment="small")
    _plot_lines(ax, series, logx=False)
    _int_ticks(ax, rows)
    ax.set_xlabel("değişken sayısı n")
    ax.set_ylabel("süre (ms, log)")
    paths.append(_finish(fig, ax, out / "time_small.png",
                         f"Küçük örneklerde süre (k = {ks[0]}) — geri izleme üstel büyür"))
    return paths


def _int_ticks(ax, rows):
    ax.set_xticks(sorted({int(r["n"]) for r in rows}))


def _quality_ratio(rows, k):
    """Her n için Σ(algoritma maliyeti) / Σ(optimal maliyet)."""
    by_key = defaultdict(dict)
    for r in rows:
        if r["experiment"] == "small" and r["k"] == str(k):
            by_key[(int(r["n"]), r["seed"])][r["algorithm"]] = r
    sums = defaultdict(lambda: defaultdict(float))
    opt = defaultdict(float)
    for (n, _), algs in by_key.items():
        bt = algs.get("backtracking")
        if not bt or bt["optimal"] != "True":
            continue
        opt[n] += float(bt["spill_cost"])
        for alg, r in algs.items():
            sums[alg][n] += float(r["spill_cost"])
    return {alg: sorted((n, v / opt[n]) for n, v in by_n.items() if opt[n] > 0)
            for alg, by_n in sums.items()}


THEORY = {
    "linear_scan": ("O(n log n + n·k)", "O(n + k)"),
    "linear_scan_knapsack": ("O(n log n + n·k²)", "O(n + k²)"),
    "welsh_powell": ("O(S log S + E + V·k)", "O(V + E)"),
}


def _loglog_slope(xs, ys):
    """log(y) = a + b·log(x) en küçük kareler eğimi b (deneysel büyüme üssü)."""
    lx = [math.log(x) for x in xs]
    ly = [math.log(y) for y in ys]
    mx, my = mean(lx), mean(ly)
    return sum((a - mx) * (b - my) for a, b in zip(lx, ly)) / sum((a - mx) ** 2 for a in lx)


def complexity_table(large: list[dict], n_min: int = 1000) -> list[str]:
    """Teorik karmaşıklık ile ölçülen büyümeyi karşılaştıran Markdown tablo satırları.

    Çok küçük n'lerde sabit maliyetler baskın olduğundan n >= n_min alınır.
    """
    acc = defaultdict(lambda: defaultdict(list))
    for r in large:
        if int(r["n"]) >= n_min:
            acc[(r["algorithm"], r["k"])][int(r["n"])].append(r)
    sizes = sorted({int(r["n"]) for r in large if int(r["n"]) >= n_min})
    lo, hi = sizes[0], sizes[-1]
    nlogn = [n * math.log(n) for n in sizes]
    lines = [f"## Teorik ve deneysel karmaşıklık (n = {lo:,}–{hi:,})".replace(",", "."), "",
             f"Artış = n={hi:,} değerinin n={lo:,} değerine oranı; üs = log-log en küçük kareler "
             "eğimi (1,00 doğrusal).".replace(",", "."), "",
             "| algoritma | k | teorik zaman | süre artışı | süre üssü | teorik bellek | bellek artışı | bellek üssü |",
             "|---|---|---|---:|---:|---|---:|---:|",
             f"| *referans: n* | | O(n) | {hi / lo:.0f}× | 1.00 | O(n) | {hi / lo:.0f}× | 1.00 |",
             f"| *referans: n log n* | | O(n log n) | {nlogn[-1] / nlogn[0]:.0f}× | "
             f"{_loglog_slope(sizes, nlogn):.2f} | | | |"]
    for alg in ("linear_scan", "linear_scan_knapsack", "welsh_powell"):
        for k in ("inf", "8", "16"):
            by_n = acc.get((alg, k))
            if not by_n:
                continue
            ns = sorted(by_n)
            t = [mean(float(r["time_ms"]) for r in by_n[n]) for n in ns]
            m = [mean(float(r["peak_kb"]) for r in by_n[n]) for n in ns]
            tt, tm = THEORY[alg]
            lines.append(f"| {STYLE[alg][2]} | {'∞' if k == 'inf' else k} | {tt} | {t[-1] / t[0]:.0f}× | "
                         f"{_loglog_slope(ns, t):.2f} | {tm} | {m[-1] / m[0]:.0f}× | "
                         f"{_loglog_slope(ns, m):.2f} |")
    edges = defaultdict(list)
    for r in large:
        if int(r["n"]) >= n_min:
            edges[int(r["n"])].append(float(r["edges"]))
    e = [mean(edges[n]) for n in sizes]
    lines += ["", f"Çakışma kenarı sayısı E: {e[0]:.0f} → {e[-1]:.0f} ({e[-1] / e[0]:.0f}×, üs "
                  f"{_loglog_slope(sizes, e):.2f}).", ""]
    return lines


def summary_table(large: list[dict], small: list[dict]) -> str:
    """Grafiklerin tablo görünümü (Markdown)."""
    nmax = max(int(r["n"]) for r in large)
    seeds = len({r["seed"] for r in large})
    lines = [f"## Büyük deney — n = {nmax:,} ({seeds} tohum ortalaması)".replace(",", "."), "",
             "| k | algoritma | register | spill sayısı | spill maliyeti | süre (ms) | bellek (KB) |",
             "|---|---|---:|---:|---:|---:|---:|"]
    for k in ("inf", "8", "16"):
        for alg in STYLE:
            rs = [r for r in large if r["n"] == str(nmax) and r["k"] == k and r["algorithm"] == alg]
            if not rs:
                continue
            m = {f: mean(float(r[f]) for r in rs) for f in
                 ("registers_used", "spill_count", "spill_cost", "time_ms", "peak_kb")}
            lines.append(f"| {'∞' if k == 'inf' else k} | {STYLE[alg][2]} | {m['registers_used']:.1f} | "
                         f"{m['spill_count']:.0f} | {m['spill_cost']:.0f} | {m['time_ms']:.0f} | "
                         f"{m['peak_kb']:.0f} |")

    lines += ["", "## Küçük deney — optimal çözüme oran (Σ maliyet / Σ optimal)", "",
              "| k | n | " + " | ".join(STYLE[a][2] for a in STYLE) + " | optimal kanıtlanan |",
              "|---|---:|" + "---:|" * (len(STYLE) + 1)]
    ks = sorted({r["k"] for r in small if r["k"] != "inf"}, key=int)
    for k in ks:
        ratio = _quality_ratio(small, k)
        for n in sorted({int(r["n"]) for r in small}):
            cells = []
            for alg in STYLE:
                v = dict(ratio.get(alg, [])).get(n)
                cells.append("–" if v is None else f"{v:.2f}")
            bts = [r for r in small if r["k"] == k and r["n"] == str(n)
                   and r["algorithm"] == "backtracking"]
            proven = sum(r["optimal"] == "True" for r in bts)
            lines.append(f"| {k} | {n} | " + " | ".join(cells) + f" | {proven}/{len(bts)} |")

    lines += ["", "## Küçük deney — spill'siz gereken register (ortalama)", "",
              "| n | alt sınır | " + " | ".join(STYLE[a][2] for a in STYLE if a != "linear_scan_knapsack") + " |",
              "|---:|---:|" + "---:|" * (len(STYLE) - 1)]
    for n in sorted({int(r["n"]) for r in small}):
        rs = [r for r in small if r["k"] == "inf" and r["n"] == str(n)]
        lb = mean(float(r["max_pressure"]) for r in rs)
        cells = []
        for alg in STYLE:
            if alg == "linear_scan_knapsack":
                continue
            vals = [float(r["registers_used"]) for r in rs if r["algorithm"] == alg]
            cells.append(f"{mean(vals):.2f}" if vals else "–")
        lines.append(f"| {n} | {lb:.2f} | " + " | ".join(cells) + " |")
    lines += [""] + complexity_table(large)
    return "\n".join(lines) + "\n"


def make_all(results: Path) -> list[Path]:
    out = results / "plots"
    out.mkdir(parents=True, exist_ok=True)
    paths: list[Path] = []
    large = _load(results / "large.csv") if (results / "large.csv").exists() else []
    small = _load(results / "small.csv") if (results / "small.csv").exists() else []
    if large:
        paths += plot_large(large, out)
    if small:
        paths += plot_small(small, out)
    if large and small:
        p = results / "summary.md"
        p.write_text(summary_table(large, small), encoding="utf-8")
        paths.append(p)
    return paths


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    results = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent / "results"
    for path in make_all(results):
        print("yazıldı:", path)
