#pragma once

#include "graph.h"
#include "names.h"
#include "result.h"

#include <limits>
#include <ostream>
#include <stdexcept>

namespace lab {

enum class Algorithm { Dijkstra, BellmanFord };

namespace detail {

// Оба слагаемых неотрицательны. Вычитаем большее, чтобы не потерять
// малую добавку при проверке суммы, близкой к границе вещественного типа.
template<class W>
bool sumFits(W a, W b) {
    constexpr W limit = std::numeric_limits<W>::max();
    return a < b ? a <= limit - b : b <= limit - a;
}

template<class W>
bool relax(Paths<W>& paths, int u, const Edge<W>& edge, std::ostream* trace) {
    const int v = edge.to;
    if (!sumFits(paths.distance[u], edge.weight))
        return false;
    const W candidate = paths.distance[u] + edge.weight;
    // При равенстве не меняем родителя, в том числе на цикле нулевого веса.
    if (paths.reachable[v] && candidate >= paths.distance[v])
        return false;

    if (trace) {
        *trace << "  " << vertexName(u) << " → " << vertexName(v) << "   "
               << paths.distance[u] << " + " << edge.weight << " = " << candidate;
        if (paths.reachable[v])
            *trace << " (было " << paths.distance[v] << ")";
        *trace << '\n';
    }
    paths.reachable[v] = true;
    paths.distance[v] = candidate;
    paths.parent[v] = u;
    return true;
}

template<class W>
int nearest(const Paths<W>& paths, const DynamicArray<bool>& done) {
    int best = -1;
    for (int v = 0; v < done.GetSize(); ++v) {
        if (done[v] || !paths.reachable[v])
            continue;
        if (best == -1 || paths.distance[v] < paths.distance[best])
            best = v;
    }
    return best;
}

template<class W>
void dijkstra(const Graph<W>& g, Paths<W>& paths, std::ostream* trace) {
    DynamicArray<bool> done(g.size());
    while (true) {
        const int u = nearest(paths, done);
        if (u == -1)
            break;

        // Неотрицательные веса гарантируют окончательность текущего минимума.
        done[u] = true;
        if (trace)
            *trace << "Фиксируем " << vertexName(u) << " = " << paths.distance[u] << '\n';
        const MutableArraySequence<Edge<W>>& edges = g.neighbors(u);
        for (int i = 0; i < edges.GetLength(); ++i)
            relax(paths, u, edges[i], trace);
    }
}

template<class W>
void bellmanFord(const Graph<W>& g, Paths<W>& paths, std::ostream* trace) {
    for (int pass = 1; pass < g.size(); ++pass) {
        bool changed = false;
        if (trace)
            *trace << "Проход " << pass << '\n';

        // Ребро хранится у обоих концов. Обновления видны уже в этом проходе.
        for (int u = 0; u < g.size(); ++u) {
            if (!paths.reachable[u])
                continue;
            const MutableArraySequence<Edge<W>>& edges = g.neighbors(u);
            for (int i = 0; i < edges.GetLength(); ++i) {
                if (relax(paths, u, edges[i], trace))
                    changed = true;
            }
        }
        if (!changed) {
            if (trace)
                *trace << "Улучшений нет, поиск завершён.\n";
            break;
        }
    }
}

// Отбрасывать весь ответ при первой слишком большой сумме нельзя:
// к той же вершине ещё может найтись более дешёвый путь.
template<class W>
void checkOverflow(const Graph<W>& g, const Paths<W>& paths) {
    for (int v = 0; v < g.size(); ++v) {
        if (paths.reachable[v])
            continue;
        const MutableArraySequence<Edge<W>>& edges = g.neighbors(v);
        for (int i = 0; i < edges.GetLength(); ++i) {
            if (paths.reachable[edges[i].to])
                throw std::overflow_error("Расстояние выходит за диапазон типа веса");
        }
    }
}

}  // namespace detail

template<class W>
Paths<W> shortestPaths(const Graph<W>& g, int source, Algorithm algorithm,
                       std::ostream* trace = nullptr) {
    const int n = g.size();
    if (source < 0 || source >= n)
        throw std::out_of_range("Нет такой исходной вершины");

    Paths<W> paths{source, DynamicArray<bool>(n), DynamicArray<W>(n), DynamicArray<int>(n)};
    for (int v = 0; v < n; ++v)
        paths.parent[v] = -1;
    paths.reachable[source] = true;
    paths.distance[source] = W{};
    if (trace)
        *trace << "Источник " << vertexName(source) << " = 0\n";

    switch (algorithm) {
        case Algorithm::Dijkstra:
            detail::dijkstra(g, paths, trace);
            break;
        case Algorithm::BellmanFord:
            detail::bellmanFord(g, paths, trace);
            break;
        default:
            throw std::invalid_argument("Неизвестный алгоритм поиска");
    }
    detail::checkOverflow(g, paths);
    return paths;
}

template<class W>
Components components(const Graph<W>& g, std::ostream* trace = nullptr) {
    Components parts{0, DynamicArray<int>(g.size())};
    for (int u = 0; u < g.size(); ++u)
        parts.label[u] = -1;

    // Метка ставится при добавлении. Вершина занимает ровно одно место
    // в очереди за весь обход, поэтому достаточно массива из V элементов.
    DynamicArray<int> queue(g.size());
    int head = 0;
    int tail = 0;
    for (int start = 0; start < g.size(); ++start) {
        if (parts.label[start] != -1)
            continue;
        parts.label[start] = parts.count++;
        queue[tail++] = start;
        if (trace)
            *trace << "Компонента " << parts.count << ", начало " << vertexName(start) << '\n';

        while (head < tail) {
            const int u = queue[head++];
            if (trace)
                *trace << "Извлекаем " << vertexName(u) << '\n';
            const MutableArraySequence<Edge<W>>& edges = g.neighbors(u);
            for (int i = 0; i < edges.GetLength(); ++i) {
                const int v = edges[i].to;
                if (parts.label[v] == -1) {
                    parts.label[v] = parts.label[u];
                    queue[tail++] = v;
                    if (trace)
                        *trace << "  В очередь " << vertexName(v) << '\n';
                }
            }
        }
    }
    return parts;
}

}  // namespace lab
