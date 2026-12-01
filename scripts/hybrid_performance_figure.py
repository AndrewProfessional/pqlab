"""Compare matched HQC and ML-KEM envelope measurements at the same payload size."""

import math
import statistics

from presentation_style import BLUE, GRID, INK, MUTED, ORANGE, TEAL, number, slide


PAIRS = ((1, "ML-KEM-512", "HQC-1", BLUE, "o"),
         (3, "ML-KEM-768", "HQC-3", TEAL, "s"),
         (5, "ML-KEM-1024", "HQC-5", ORANGE, "^"))
AEAD = "/AES-256-GCM"


def size_label(size):
    for divisor, unit in ((2**20, "МиБ"), (2**10, "КиБ")):
        if size >= divisor and size % divisor == 0:
            return f"{size // divisor} {unit}"
    return f"{size} Б"


def paired_ratios(series):
    wanted = {name + AEAD for _, mlkem, hqc, _, _ in PAIRS for name in (mlkem, hqc)}
    sizes = sorted({size for primitive, name, _, size in series.summary
                    if primitive == "hybrid" and name in wanted})
    if len(sizes) < 2 or sizes[0] <= 0:
        raise ValueError("Для сравнения seal/open нужны хотя бы два положительных размера буфера")
    ratios = {}
    for level, mlkem, hqc, _, _ in PAIRS:
        for operation in ("seal", "open"):
            for size in sizes:
                ml = ("hybrid", mlkem + AEAD, operation, size)
                hq = ("hybrid", hqc + AEAD, operation, size)
                if ml not in series.summary or hq not in series.summary:
                    raise ValueError(f"В гибридной серии отсутствует пара {mlkem}/{hqc}, {operation}, {size} Б")
                per_run = [run[hq]["median_ns"] / run[ml]["median_ns"] for run in series.runs]
                ratios[level, operation, size] = (statistics.median(per_run), min(per_run), max(per_run))
    return sizes, ratios


def hybrid_fig(plt, series):
    from matplotlib.lines import Line2D
    from matplotlib.ticker import FixedLocator, FuncFormatter, NullLocator

    sizes, ratios = paired_ratios(series)
    last = max(sizes)
    endings = [ratios[level, op, last][0] for level, *_ in PAIRS for op in ("seal", "open")]
    times_ms = [series.summary["hybrid", name + AEAD, op, last]["median_run_ns"] / 1e6
                for _, ml, hq, _, _ in PAIRS for name in (ml, hq) for op in ("seal", "open")]
    fig = slide(plt, "Как KEM влияет на время обработки данных",
                f"На {size_label(last)} полный вызов занимает {number(min(times_ms))}–{number(max(times_ms))} мс. "
                f"Отношение времени HQC к ML-KEM — {number(min(endings), 2)}–{number(max(endings), 2)}.")
    handles = [Line2D([], [], color=color, marker=marker, markerfacecolor="white", markeredgewidth=1.5,
                      lw=2, label=f"{hqc} / {ml}")
               for _, ml, hqc, color, marker in PAIRS]
    fig.legend(handles=handles, loc="center left", bbox_to_anchor=(.055, .769), ncol=3,
               frameon=False, labelcolor=INK, fontsize=15, columnspacing=2, borderaxespad=0)

    low = min(.9, *(item[1] for item in ratios.values())) / 1.24
    high = max(1.1, *(item[2] for item in ratios.values())) * 1.3
    ticks = [a * 10**p for p in range(math.floor(math.log10(low)), math.ceil(math.log10(high)) + 1)
             for a in (1, 2, 5) if low <= a * 10**p <= high]
    x_pad = (sizes[-1] / sizes[0])**.045
    for index, (op, title) in enumerate((("seal", "Шифрование · seal"), ("open", "Расшифрование · open"))):
        ax = fig.add_axes([.09 + .488 * index, .29, .389, .36])
        ax.set_title(title, fontsize=20, loc="left", weight="bold", color=INK, pad=13)
        ax.set_xscale("log", base=2)
        ax.set_yscale("log")
        ax.set(xlim=(sizes[0] / x_pad, sizes[-1] * x_pad), ylim=(low, high))
        ax.set_xticks(sizes, [size_label(size) for size in sizes])
        ax.yaxis.set_major_locator(FixedLocator(ticks))
        ax.yaxis.set_major_formatter(FuncFormatter(lambda value, _: number(value, 2) + "×"))
        ax.yaxis.set_minor_locator(NullLocator())
        ax.xaxis.set_minor_locator(NullLocator())
        ax.tick_params(length=0, pad=7, colors=MUTED, labelsize=13)
        ax.spines[:].set_visible(False)
        ax.grid(axis="y", color=GRID, lw=.9)
        ax.axhspan(.9, 1.1, color=GRID, alpha=.72, lw=0, zorder=0)
        ax.axhline(1, color=MUTED, ls="--", lw=1.2)
        for level, _, _, color, marker in PAIRS:
            triples = [ratios[level, op, size] for size in sizes]
            centers = [v for v, _, _ in triples]
            spread = [[v - lo for v, lo, _ in triples], [hi - v for v, _, hi in triples]]
            ax.errorbar(sizes, centers, yerr=spread, color=color, marker=marker, lw=2.2,
                        capsize=3, markersize=7, markerfacecolor="white", markeredgewidth=1.5)
        ax.set_xlabel("Размер буфера", color=MUTED, labelpad=9, fontsize=14)
        if index == 0:
            ax.set_ylabel("Время HQC / время ML-KEM", color=MUTED, labelpad=8, fontsize=14)
    fig.text(.057, .157, "1× — одинаковое время для пары одной категории. Серая полоса — разница "
             "в пределах 10 %. Обе шкалы логарифмические.", color=INK, fontsize=14)
    statistic = ("Точки — отношения медиан одного прогона." if len(series.runs) == 1 else
                 "Точки — медианы отношений, отрезки — минимум и максимум по прогонам.")
    fig.text(.057, .102, f"{statistic} AES-256-GCM, буфер в памяти, без дискового ввода-вывода.",
             color=MUTED, fontsize=13)
    meta = series.metadata
    fig.text(.057, .045, f"{meta['cpu']}  ·  {meta['compiler']}  ·  {meta['commit']}  ·  "
             f"Независимых прогонов — {len(series.runs)}", color=MUTED, fontsize=11.5)
    return fig
