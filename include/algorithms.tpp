#pragma once

#include <limits>
#include <stdexcept>

namespace lab {
namespace detail {

// Оба слагаемых неотрицательны. Вычитаем большее, чтобы не потерять
// малую добавку при проверке суммы, близкой к границе вещественного типа.
template<class W>
bool sumFits(W a, W b) {
    constexpr W limit = std::numeric_limits<W>::max();
    return a < b ? a <= limit - b : b <= limit - a;
}

template<class W>
bool relax(DynamicArray<Mark<W>>& marks, int u, const Edge<W>& edge, Trace<W>* trace) {
    const W base = marks[u].distance;
    if (!sumFits(base, edge.weight))
        return false;

    const W candidate = base + edge.weight;
    Mark<W>& next = marks[edge.to];
    // При равенстве не меняем родителя, в том числе на цикле нулевого веса.
    if (next.reached && candidate >= next.distance)
        return false;
    if (trace) {
        const StepKind kind = next.reached ? StepKind::Improve : StepKind::Discover;
        trace->Append({kind, u, edge.to, candidate, next.distance, base, edge.weight});
    }
    next = {true, candidate, u};
    return true;
}

template<class W>
int nearest(const DynamicArray<Mark<W>>& marks, const DynamicArray<bool>& done) {
    int best = -1;
    for (int v = 0; v < marks.GetSize(); ++v) {
        if (done[v] || !marks[v].reached)
            continue;
        if (best == -1 || marks[v].distance < marks[best].distance)
            best = v;
    }
    return best;
}

template<class W>
void dijkstra(const Graph<W>& g, DynamicArray<Mark<W>>& marks, Trace<W>* trace) {
    DynamicArray<bool> done(g.size());
    while (true) {
        const int u = nearest(marks, done);
        if (u == -1)
            break;

        // Неотрицательные веса гарантируют окончательность текущего минимума.
        done[u] = true;
        if (trace)
            trace->Append({StepKind::Settle, u, -1, marks[u].distance});
        const Sequence<Edge<W>>& edges = g.neighbors(u);
        for (int i = 0; i < edges.GetLength(); ++i)
            relax(marks, u, edges[i], trace);
    }
}

template<class W>
int bellmanFord(const Graph<W>& g, DynamicArray<Mark<W>>& marks, Trace<W>* trace) {
    int passes = 0;
    while (passes < g.size() - 1) {
        ++passes;
        bool changed = false;
        if (trace)
            trace->Append({StepKind::Pass, passes});

        // Ребро хранится у обоих концов. Обновления видны уже в этом проходе.
        for (int u = 0; u < g.size(); ++u) {
            if (!marks[u].reached)
                continue;
            const Sequence<Edge<W>>& edges = g.neighbors(u);
            for (int i = 0; i < edges.GetLength(); ++i) {
                if (relax(marks, u, edges[i], trace))
                    changed = true;
            }
        }
        if (!changed) {
            if (trace)
                trace->Append({StepKind::Stable});
            break;
        }
    }
    return passes;
}

// Отбрасывать весь ответ при первой слишком большой сумме нельзя:
// к той же вершине ещё может найтись более дешёвый путь.
template<class W>
void checkOverflow(const Graph<W>& g, const Paths<W>& paths) {
    for (int v = 0; v < g.size(); ++v) {
        if (paths.reachable(v))
            continue;
        const Sequence<Edge<W>>& edges = g.neighbors(v);
        for (int i = 0; i < edges.GetLength(); ++i) {
            if (paths.reachable(edges[i].to))
                throw std::overflow_error("Расстояние выходит за диапазон типа веса");
        }
    }
}

} // namespace detail

template<class W>
Paths<W> shortestPaths(const Graph<W>& g, int source, Algorithm algorithm, Trace<W>* trace) {
    return shortestPaths(g, source, algorithm, trace, nullptr);
}

template<class W>
Paths<W> shortestPaths(const Graph<W>& g, int source, Algorithm algorithm,
                       Trace<W>* trace, int* passes) {
    g.checkVertex(source);
    Paths<W> paths(source, g.size());
    if (trace) {
        *trace = Trace<W>();
        trace->Append({StepKind::Source, source});
    }

    int rounds = 0;
    switch (algorithm) {
        case Algorithm::Dijkstra:
            detail::dijkstra(g, paths.marks_, trace);
            break;
        case Algorithm::BellmanFord:
            rounds = detail::bellmanFord(g, paths.marks_, trace);
            break;
        default:
            throw std::invalid_argument("Неизвестный алгоритм поиска");
    }
    detail::checkOverflow(g, paths);
    if (passes)
        *passes = rounds;
    return paths;
}

template<class W>
Components components(const Graph<W>& g) {
    return components<W>(g, nullptr);
}

template<class W>
Components components(const Graph<W>& g, Trace<W>* trace) {
    Components parts(g.size());
    if (trace)
        *trace = Trace<W>();

    // Метка ставится при добавлении. Вершина занимает ровно одно место
    // в очереди за весь обход, поэтому достаточно массива из V элементов.
    DynamicArray<int> queue(g.size());
    int head = 0;
    int tail = 0;
    for (int start = 0; start < g.size(); ++start) {
        if (parts.label(start) != -1)
            continue;
        parts.labels_[start] = parts.count_++;
        queue[tail++] = start;
        if (trace) {
            trace->Append({StepKind::Component, start, parts.count()});
            trace->Append({StepKind::Enqueue, start});
        }

        while (head < tail) {
            const int u = queue[head++];
            if (trace)
                trace->Append({StepKind::Dequeue, u});
            const Sequence<Edge<W>>& edges = g.neighbors(u);
            for (int i = 0; i < edges.GetLength(); ++i) {
                const int v = edges[i].to;
                if (parts.label(v) == -1) {
                    parts.labels_[v] = parts.label(u);
                    queue[tail++] = v;
                    if (trace)
                        trace->Append({StepKind::Enqueue, v});
                }
            }
        }
    }
    return parts;
}

} // namespace lab
