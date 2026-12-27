"""Проверка серии Release и построение трёх SVG средствами стандартной библиотеки Python."""
import csv
import math
import statistics
import sys
from pathlib import Path
from xml.sax.saxutils import escape

SIZES = (64, 128, 256, 512)
REPEATS = 15
METHODS = ("dijkstra", "bellman_ford", "bfs")
NAMES = ("Дейкстра", "Беллман — Форд", "Компоненты, BFS")
COLORS = ("#006b70", "#ba481f", "#65459a")
ORDERS = ("ascending", "descending", "shuffled")
INK, GRAY, GRID = "#142f48", "#40596a", "#ccdae1"


def scenarios(v):
    # Название панели, топология, число рёбер, источник.
    maximum = v * (v - 1) // 2
    return [
        ("Цепь от вершины 0", "chain", v - 1, 0),
        ("Цепь от вершины V − 1", "chain", v - 1, v - 1),
        ("Звезда от центра", "star", v - 1, 0),
        ("Случайный, E = V/2", "random", v // 2, 0),
        ("Случайный, E = 3V", "random", 3 * v, 0),
        ("Случайный, 25% пар", "random", maximum // 4, 0),
        ("Полный граф", "complete", maximum, 0),
    ]


def check_metrics(row, v, e, source, topology):
    r, p, k = (int(row[key]) for key in ("reachable", "bellman_passes", "components"))
    # Рёбер должно хватать, чтобы связать каждую компоненту.
    if not (1 <= r <= v and max(1, v - e) <= k <= v - r + 1 and (r == v) == (k == 1)):
        raise ValueError("Несовместимые числа вершин, рёбер и компонент")
    if not 1 <= p <= min(r, v - 1):
        raise ValueError("Некорректное число проходов Беллмана — Форда")
    if topology != "random" and r != v:
        raise ValueError("Цепь, звезда и полный граф должны быть связными")
    if topology in ("chain", "star") and p != (2 if source == 0 else v - 1):
        raise ValueError("Число проходов не соответствует направлению поиска")
    return r, p, k


def check_times(row):
    medians = []
    for method in METHODS:
        samples = [float(row[f"{method}_{i}_us"]) for i in range(1, REPEATS + 1)]
        if any(not math.isfinite(x) or x <= 0 for x in samples):
            raise ValueError(f"{method} — требуется положительное конечное время")
        # При 15 запусках медиана совпадает с одним из сохранённых замеров.
        median = statistics.median(samples)
        if median != float(row[f"{method}_median_us"]):
            raise ValueError(f"{method} — медиана расходится с исходными измерениями")
        medians.append(median)
    return medians


def read_series(path):
    sizes = [[] for _ in scenarios(SIZES[0])]
    orders = {768: [], 8160: []}
    metrics = {}
    with path.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        for row in reader:
            try:
                if None in row or None in row.values() or len(row) != 18 + REPEATS * 3:
                    raise ValueError("Неполная строка или лишнее поле")
                if (row["build"] != "Release" or int(row["repeats"]) != REPEATS
                        or (int(row["seed"]), float(row["low"]), float(row["high"])) != (913, 1, 20)):
                    raise ValueError("Неожиданные параметры измерения")
                v, e, s = (int(row[k]) for k in ("vertices", "edges", "source"))
                topology, order = row["topology"], row["edge_order"]
                if row["shuffle_seed"] != ("2718" if order == "shuffled" else ""):
                    raise ValueError("Ошибочное зерно перестановки")
                counts = check_metrics(row, v, e, s, topology)
                medians = check_times(row)
                if row["experiment"] == "size" and order == "generated":
                    keys = [case[1:] for case in scenarios(v)]
                    group = sizes[keys.index((topology, e, s))]
                    if len(group) >= len(SIZES) or v != SIZES[len(group)]:
                        raise ValueError("Неожиданный размер или повтор серии")
                    metrics[v, e, s, topology] = counts
                    group.append(medians)
                elif (row["experiment"] == "order" and v == 256 and e in orders
                      and topology == "random" and s == 0):
                    if ORDERS.index(order) != len(orders[e]):
                        raise ValueError("Нарушена последовательность трёх порядков")
                    if metrics[v, e, s, topology] != counts:
                        raise ValueError("После перестановки изменились показатели графа или проходы")
                    orders[e].append(medians)
                else:
                    raise ValueError("Неизвестный сценарий")
            except (ValueError, KeyError) as error:
                raise ValueError(f"Строка {reader.line_num}. {error}") from error
    if any(len(g) != 4 for g in sizes) or any(len(g) != 3 for g in orders.values()):
        raise ValueError("Нужны семь серий по четыре размера и две тройки порядков")
    return sizes, orders, metrics


class Svg:
    def __init__(self, title, height):
        self.items = [
            f'<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="{height}" '
            f'viewBox="0 0 1280 {height}">',
            f'<title>{escape(title)}</title>',
            f'<rect width="1280" height="{height}" fill="white"/>',
            '<g font-family="Arial, sans-serif">',
        ]
        self.text(32, 46, title, 30, True)

    def text(self, x, y, value, size=17, bold=False, align="start", color=INK):
        weight = "bold" if bold else "normal"
        self.items.append(f'<text x="{x}" y="{y:.2f}" text-anchor="{align}" font-size="{size}" '
                          f'font-weight="{weight}" fill="{color}">{escape(str(value))}</text>')

    def rect(self, x, y, w, h, color):
        self.items.append(f'<rect x="{x}" y="{y}" width="{w:.2f}" height="{h}" fill="{color}"/>')

    def line(self, points, method):
        coords = " ".join(f"{x:.2f},{y:.2f}" for x, y in points)
        color = COLORS[method]
        self.items.append(f'<polyline points="{coords}" fill="none" stroke="{color}" stroke-width="3"/>')
        for x, y in points:
            shape = (f'rect x="{x - 5}" y="{y - 5:.2f}" width="10" height="10"' if method == 1
                     else f'circle cx="{x}" cy="{y:.2f}" r="5.6"')
            self.items.append(f'<{shape} fill="{color}" stroke="white" stroke-width="1.5"/>')

    def save(self, path):
        path.write_text("\n".join(self.items + ["</g></svg>", ""]), encoding="utf-8")


def sparse_table(svg, metrics):
    svg.text(972, 458, "Связность при E = V/2", 20, True)
    columns = (1006, 1101, 1207, 1242)
    for x, title in zip(columns, ("V", "Доступно", "Компонент", "P")):
        svg.text(x, 500, title, 17, True, "end", GRAY)
    for i, v in enumerate(SIZES):
        r, p, k = metrics[v, v // 2, 0, "random"]
        y = 543 + 41 * i
        svg.rect(972, y - 28, 272, 1, GRID)
        for x, value in zip(columns, (v, r, k, p)):
            svg.text(x, y, value, 19, False, "end")
    svg.text(972, 713, "P — число проходов", 16, False, color=GRAY)
    svg.text(972, 733, "Беллмана — Форда.", 16, False, color=GRAY)


def size_chart(sizes, metrics, bfs=False):
    title = "Компоненты связности при обходе в ширину" if bfs else "Кратчайшие пути от одной вершины"
    svg = Svg(title, 814)
    columns = 3 if bfs else 4
    cases = (0, 2, 3, 4, 5, 6) if bfs else (0, 1, 2, 6, 3, 4, 5)
    methods = (2,) if bfs else (0, 1)
    for i, method in enumerate(methods):
        x = (1008 if bfs else 854) + i * 178
        svg.line([(x, 38), (x + 25, 38)], method)
        svg.text(x + 40, 45, NAMES[method], 19, True)
    svg.text(32, 82, "По горизонтали — число вершин V. По вертикали — медиана 15 запусков, мкс. "
             "Шаг шкалы времени означает рост в 10 раз.", 18, color=GRAY)
    logs = [math.log10(row[m]) for c in cases for row in sizes[c] for m in methods]
    lo = math.floor(min(logs))
    hi = max(lo + 1, math.ceil(max(logs)))
    panel = 1248 // columns
    width, height = panel - 104, 210
    for i, case in enumerate(cases):
        left = 32 + i % columns * panel
        top = 168 + i // columns * 324
        title = "Цепь" if bfs and case == 0 else scenarios(SIZES[0])[case][0]
        svg.text(left, top - 34, title, 20, True)
        x0 = left + 65
        for exponent in range(lo, hi + 1):
            y = top + height * (hi - exponent) / (hi - lo)
            tick = f"{10 ** exponent:g}".replace(".", ",")
            svg.text(x0 - 11, y + 6, tick, 16, False, "end", GRAY)
            svg.rect(x0, y, width, 1.3, GRID)
        xs = [x0 + k * width / 3 for k in range(4)]
        for x, v in zip(xs, SIZES):
            svg.text(x, top + height + 29, v, 17, False, "middle")
        for method in methods:
            svg.line([(x, top + height * (hi - math.log10(row[method])) / (hi - lo))
                      for x, row in zip(xs, sizes[case])], method)
    if not bfs:
        sparse_table(svg, metrics)
    svg.rect(32, 756, 1216, 1, GRID)
    note = ("BFS обходит весь граф. Для цепи взята первая серия." if bfs else
            "Источник — вершина 0, кроме второй цепи.")
    svg.text(32, 791, note + "   Release, зерно генератора 913, веса от 1 до 20.", 18, color=GRAY)
    return svg


def order_chart(orders, metrics):
    svg = Svg("Влияние порядка вставки рёбер", 730)
    svg.text(32, 83, "Случайный граф, V = 256, источник 0. Медиана 15 запусков, мкс. "
             "Перестановка и построение графа исключены из замера.", 18, color=GRAY)
    svg.rect(900, 108, 348, 496, "#f5f2fa")
    starts = (232, 576, 926)
    for method, x in enumerate(starts):
        svg.text(x, 145, NAMES[method], 22, True, color=COLORS[method])
    for i, (e, rows) in enumerate(orders.items()):
        y = 189 + i * 219
        r, p, k = metrics[256, e, 0, "random"]
        svg.text(32, y, f"E = {e:,}".replace(",", " "), 20, True)
        svg.text(232, y, f"Доступно {r} из 256 вершин. Число проходов — {p}.", 17, color=GRAY)
        svg.text(926, y, f"Число компонент — {k}", 17, color=GRAY)
        for j, name in enumerate(("По возрастанию", "По убыванию", "Перемешаны")):
            line = y + 46 + j * 48
            svg.text(32, line, name, 18)
            for method, x in enumerate(starts):
                maximum = max(row[method] for row in rows)
                value = rows[j][method]
                svg.rect(x, line - 16, 204 * value / maximum, 19, COLORS[method])
                svg.text(x + 294, line, f"{value:.3f}".replace(".", ","), 18, True, "end")
        if i == 0:
            svg.rect(32, y + 177, 1216, 1, GRID)
    svg.rect(32, 620, 1216, 1, GRID)
    svg.text(32, 657, "В каждой тройке полос своя шкала от нуля. Сравнивайте порядки внутри одной тройки.", 18, True)
    svg.text(32, 695, "Ключ сортировки — вес, меньший и больший номера вершин. Зерно графа 913, перестановки 2718. Сборка Release.", 18, color=GRAY)
    return svg


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("python3 tools/chart.py путь/series.csv путь/series.svg")
    output = Path(sys.argv[2])
    try:
        sizes, orders, metrics = read_series(Path(sys.argv[1]))
        size_chart(sizes, metrics).save(output)
        size_chart(sizes, metrics, bfs=True).save(output.with_name(output.stem + "-bfs.svg"))
        order_chart(orders, metrics).save(output.with_name(output.stem + "-order.svg"))
    except (OSError, ValueError) as error:
        sys.exit(str(error))
    print("Сверены 34 строки, 1530 измерений и 102 медианы. Построены три графика.")
