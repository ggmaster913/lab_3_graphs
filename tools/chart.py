"""Проверка сырых измерений и построение SVG. Используется только стандартная библиотека Python."""
import csv
import math
import statistics
import sys
from pathlib import Path

TITLES = [
    "Цепь от первой вершины", "Цепь от последней вершины", "Звезда от центра",
    "Случайный граф, E = 3V", "Случайный граф, 25% пар", "Полный граф",
]
METHODS = ["dijkstra", "bellman_ford"]
COLORS = ["#00736f", "#ad4819"]
SIZES = [64, 128, 256, 512]


def read_series(path):
    groups = [[] for _ in TITLES]
    with path.open(encoding="utf-8", newline="") as stream:
        for index, row in enumerate(csv.DictReader(stream)):
            v = int(row["vertices"])
            m = v * (v - 1) // 2
            case = index % len(TITLES)
            expected = [
                ("chain", v-1, 0), ("chain", v-1, v-1), ("star", v-1, 0),
                ("random", 3*v, 0), ("random", m//4, 0), ("complete", m, 0),
            ]
            actual = row["topology"], int(row["edges"]), int(row["source"])
            params = tuple(float(row[k]) for k in ("seed", "low", "high", "repeats"))
            if (actual != expected[case] or params != (913, 1, 20, 15)
                    or index >= 24 or v != SIZES[index // 6]):
                raise ValueError(f"Неожиданные параметры строки {index + 2}")
            medians = []
            for name in METHODS:
                samples = [float(row[f"{name}_{i}_us"]) for i in range(1, 16)]
                if any(not math.isfinite(x) or x <= 0 for x in samples):
                    raise ValueError("Для логарифмической шкалы нужны положительные значения")
                median = statistics.median(samples)
                if abs(median - float(row[f"{name}_median_us"])) > 0.00051:
                    raise ValueError(f"Не совпала медиана в строке {index + 2}")
                medians.append(median)
            groups[case].append(medians)
    if any(len(group) != 4 for group in groups):
        raise ValueError("Нужны шесть серий по четыре размера")
    return groups


def draw(groups):
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1260" height="800" viewBox="0 0 1260 800">',
           '<title>Время поиска от одного источника в микросекундах</title>',
           '<rect width="1260" height="800" fill="white"/>',
           '<g font-family="Arial, sans-serif" fill="#14344d">']

    def label(x, y, text, size=16, bold=False, align="start"):
        weight = "bold" if bold else "normal"
        svg.append(f'<text x="{x}" y="{y}" text-anchor="{align}" font-size="{size}" '
                   f'font-weight="{weight}">{text}</text>')

    def marker(x, y, method):
        if method:
            shape = f'rect x="{x-5}" y="{y-5:.2f}" width="10" height="10"'
        else:
            shape = f'circle cx="{x}" cy="{y:.2f}" r="5.6"'
        svg.append(f'<{shape} fill="{COLORS[method]}" stroke="white" stroke-width="1.5"/>')

    label(30, 46, "Сколько времени занимает поиск от одного источника", 29, True)
    label(30, 81, "Медиана 15 запусков, мкс. По вертикали каждый шаг увеличивает время в 10 раз.", 18)
    for i, name in enumerate(["Дейкстра", "Беллман — Форд"]):
        x = 891 + i * 145
        marker(x, 75, i)
        label(x + 15, 81, name, 18, True)

    logs = [math.log10(t) for group in groups for pair in group for t in pair]
    lo = math.floor(min(logs))
    hi = max(lo + 1, math.ceil(max(logs)))
    for i, group in enumerate(groups):
        x0 = 91 + (i % 3) * 410
        y0 = 172 + (i // 3) * 310
        label(x0 - 57, y0 - 36, TITLES[i], 20, True)
        for exponent in range(lo, hi + 1):
            y = y0 + 202 * (hi - exponent) / (hi - lo)
            label(x0 - 11, y + 5, f"{10**exponent:g}", 15, align="end")
            svg.append(f'<path d="M{x0} {y}h309" stroke="#cfdee3"/>')
        for k, size in enumerate(SIZES):
            label(x0 + k * 103, y0 + 227, size, align="middle")
        for method in (0, 1):
            points = [(x0 + k * 103, y0 + 202 * (hi - math.log10(pair[method])) / (hi - lo))
                      for k, pair in enumerate(group)]
            coords = " ".join(f"{x},{y:.2f}" for x, y in points)
            svg.append(f'<polyline points="{coords}" fill="none" stroke="{COLORS[method]}" stroke-width="3"/>')
            for x, y in points:
                marker(x, y, method)
    label(30, 768, "По горизонтали — число вершин V. Поиск начинается с вершины 0, кроме второй цепи. Зерно генератора 913.", 17)
    return "\n".join(svg + ["</g></svg>", ""])


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("python3 tools/chart.py путь/series.csv путь/series.svg")
    data = read_series(Path(sys.argv[1]))
    Path(sys.argv[2]).write_text(draw(data), encoding="utf-8")
    print("Сверены 24 строки, 720 измерений и 48 медиан.")
