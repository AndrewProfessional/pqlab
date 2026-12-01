"""Presentation figures for native ML-KEM and HQC measurements from pqbench."""

import math
import statistics

from presentation_style import BLUE, FIGURE_STYLE, GRID, INK, MUTED, TEAL, number, slide, span


KEMS = ("ML-KEM-512", "ML-KEM-768", "ML-KEM-1024", "HQC-1", "HQC-3", "HQC-5")
OPERATIONS = (("keygen", "Генерация ключей"), ("encaps", "Инкапсуляция"), ("decaps", "Декапсуляция"))


def _validate_series(series):
    if not series.runs:
        raise ValueError("Для сравнения KEM нужна непустая серия pqbench")
    for kem in KEMS:
        for operation, _ in OPERATIONS:
            if ("KEM", kem, operation, 0) not in series.summary:
                raise ValueError(f"В серии pqbench нет результата {kem} / {operation}")


def _limits(low, high):
    margin = max(.13, .11 * (math.log10(high) - math.log10(low)))
    return low / 10**margin, high * 10**margin


def _log_axis(ax, axis, low, high, formatter, max_ticks=6):
    from matplotlib.ticker import FixedLocator, FuncFormatter, NullLocator

    left, right = _limits(low, high)
    if axis == "x":
        ax.set_xscale("log")
        ax.set_xlim(left, right)
        ticker = ax.xaxis
    else:
        ax.set_yscale("log")
        ax.set_ylim(left, right)
        ticker = ax.yaxis
    powers = range(math.floor(math.log10(left)), math.ceil(math.log10(right)) + 1)
    ticks = [factor * 10.0**power for power in powers
             for factor in (1, 2, 5) if left <= factor * 10.0**power <= right]
    if len(ticks) > max_ticks:
        decades = [10.0**power for power in powers if left <= 10.0**power <= right]
        ticks = decades or ticks
        ticks = ticks[::math.ceil(len(ticks) / max_ticks)]
    ticker.set_major_locator(FixedLocator(ticks or [low]))
    ticker.set_minor_locator(NullLocator())
    ticker.set_major_formatter(FuncFormatter(lambda value, _: formatter(value)))


def _style_axes(ax):
    ax.spines[:].set_visible(False)
    ax.set_axisbelow(True)
    ax.tick_params(length=0, pad=6, labelsize=13, colors=MUTED)


def _footer(fig, series):
    counts = [run["KEM", name, op, 0]["iterations"]
              for run in series.runs for name in KEMS for op, _ in OPERATIONS]
    meta = series.metadata
    fig.text(.057, .045,
             f"{meta['cpu']}  ·  {meta['compiler']}  ·  {meta['commit']}  ·  "
             f"Прогонов — {len(series.runs)}, вызовов на операцию в каждом — {span(counts)}.",
             color=MUTED, fontsize=11.5)


def perf_fig(plt, series):
    """Plot all six KEMs on matched time scales, preserving between-run variability."""
    _validate_series(series)
    rows = series.summary
    low = min(rows["KEM", name, op, 0]["min_run_ns"] for name in KEMS for op, _ in OPERATIONS) / 1000
    high = max(rows["KEM", name, op, 0]["max_run_ns"] for name in KEMS for op, _ in OPERATIONS) / 1000
    mlkem_ms = rows["KEM", "ML-KEM-768", "decaps", 0]["median_run_ns"] / 1e6
    hqc_ms = rows["KEM", "HQC-3", "decaps", 0]["median_run_ns"] / 1e6
    subtitle = (f"В категории 3 декапсуляция занимает {number(mlkem_ms, 3)} мс у ML-KEM-768 "
                f"и {number(hqc_ms, 2)} мс у HQC-3.")
    statistic = ("Точка — медиана одного прогона." if len(series.runs) == 1 else
                 "Точка — медиана медиан прогонов, отрезок — их минимум и максимум.")
    with plt.rc_context(FIGURE_STYLE):
        fig = slide(plt, "Время операций ML-KEM и HQC", subtitle)
        for column, (op, title) in enumerate(OPERATIONS):
            left = .181 + column * .266
            fig.text(left, .745, title, size=20, color=INK, weight="bold")
            ax = fig.add_axes([left, .254, .221, .423])
            _style_axes(ax)
            _log_axis(ax, "x", low, high, lambda x: number(x, 2), max_ticks=4)
            ax.set(ylim=(-.5, 5.57))
            ax.grid(axis="x", color=GRID, linewidth=.9)
            ax.axhline(2.5, color=GRID, linewidth=1)
            ax.set_yticks(range(6), labels=tuple(reversed(KEMS)) if column == 0 else [])
            ax.tick_params(axis="y", labelsize=15, colors=INK)
            for index, name in enumerate(KEMS):
                stats = rows["KEM", name, op, 0]
                median = stats["median_run_ns"] / 1000
                shortest, longest = stats["min_run_ns"] / 1000, stats["max_run_ns"] / 1000
                color, y = (BLUE if name.startswith("ML-KEM") else TEAL), 5 - index
                if len(series.runs) > 1:
                    ax.hlines(y, shortest, longest, color=color, linewidth=2.2)
                    ax.vlines([shortest, longest], y-.07, y+.07, color=color, linewidth=1.5)
                ax.plot(median, y, "o", markersize=6.5, color=color)
                label = f"{median:,.1f}".replace(",", " ").replace(".", ",")
                ax.annotate(label, (median, y), xytext=(0, 7), textcoords="offset points",
                            ha="center", color=INK, fontsize=12.5)
        fig.text(.549, .165, "Время на операцию, мкс · логарифмическая шкала", ha="center",
                 size=16, color=INK)
        fig.text(.057, .103, f"{statistic} Случайные входы подготовлены до замера.",
                 size=13.5, color=MUTED)
        _footer(fig, series)
    return fig


def exchange_points(series, sizes):
    """Return size and the median of paired per-run Encaps + Decaps TSC medians."""
    _validate_series(series)
    points = {}
    for name in KEMS:
        size_pair = sizes.get(name)
        if not isinstance(size_pair, (tuple, list)) or len(size_pair) != 2:
            raise ValueError(f"Для {name} необходимы размеры pk и ct в байтах")
        pk, ct = size_pair
        if not all(type(size) is int and size > 0 for size in (pk, ct)):
            raise ValueError(f"Некорректная длина pk или ct для {name}")
        totals = []
        for run in series.runs:
            ticks = [run["KEM", name, op, 0]["median_cycles"] for op in ("encaps", "decaps")]
            if any(value is None or not math.isfinite(value) or value <= 0 for value in ticks):
                raise ValueError(f"Для {name} нужны измеренные такты TSC для Encaps и Decaps")
            totals.append(sum(ticks))
        points[name] = (pk + ct, statistics.median(totals))
    return points


def exchange_fig(plt, series, sizes):
    """Plot six points for the public key plus ciphertext and the two KEM operations."""
    points = exchange_points(series, sizes)
    volume_ratios = [points[hqc][0] / points[mlkem][0] for mlkem, hqc in zip(KEMS[:3], KEMS[3:])]
    ratio_range = f"{number(min(volume_ratios), 1)}–{number(max(volume_ratios), 1)}"
    with plt.rc_context(FIGURE_STYLE):
        fig = slide(plt, "Размер и стоимость обмена ключом",
                    f"В одной категории стойкости на 1 байт обмена ML-KEM приходится {ratio_range} байта у HQC.")
        ax = fig.add_axes([.09, .279, .405, .425])
        _style_axes(ax)
        volumes, cycles = zip(*points.values())
        display_bytes = lambda value: f"{value:,.0f}".replace(",", " ")
        _log_axis(ax, "x", min(volumes), max(volumes), display_bytes)
        _log_axis(ax, "y", min(cycles) / 1e6, max(cycles) / 1e6, lambda value: number(value, 3))
        ax.grid(color=GRID, linewidth=.9)
        ax.set_xlabel("Открытый ключ + шифротекст, байт", size=14, color=INK, labelpad=10)
        fig.text(.09, .753, "Encaps + Decaps, млн тактов TSC", color=INK, size=17, weight="bold")
        table_x = (.563, .714, .785, .862, .954)
        for x, label, align in zip(table_x, ("Набор", "pk, Б", "ct, Б", "Всего, Б", "Млн тактов"),
                                   ("left", "right", "right", "right", "right")):
            fig.text(x, .751, label, color=INK, size=14, weight="bold", ha=align)
        for i, name in enumerate(KEMS):
            volume, ticks = points[name]
            color = BLUE if name.startswith("ML-KEM") else TEAL
            # The level label links the point to its row even for densely spaced timings.
            category = str((1, 3, 5)[i % 3])
            y = .68 - i * .071 - (.027 if i >= 3 else 0)
            ax.plot(volume, ticks / 1e6, "o", markersize=19, color=color, zorder=3)
            ax.text(volume, ticks / 1e6, category, color="white", ha="center", va="center",
                    weight="bold", size=11, zorder=4)
            fig.text(table_x[0] - .015, y, category, color="white", size=9, weight="bold",
                     ha="center", va="center", bbox={"boxstyle": "circle,pad=.27", "fc": color, "ec": color})
            fig.text(table_x[0], y, name, size=14, color=INK, va="center")
            for x, amount in zip(table_x[1:4], (*sizes[name], volume)):
                fig.text(x, y, display_bytes(amount), size=14, color=INK, ha="right", va="center")
            fig.text(table_x[4], y, number(ticks / 1e6, 3), size=14, color=INK, ha="right", va="center")
        fig.text(.057, .154, "Обе оси логарифмические. В каждом прогоне складываются медианы Encaps и Decaps, "
                 "затем берётся медиана сумм.", size=13.5, color=INK)
        fig.text(.057, .101, "Цифры в точках — целевые категории стойкости. Объём учитывает по одной "
                 "передаче pk и ct.", size=13.5, color=MUTED)
        _footer(fig, series)
    return fig
