#pragma once

#include "algorithms.h"

#include <cmath>

namespace lab {

inline constexpr int referenceLimit = 80;

namespace detail {

// При разном порядке суммирования дробных весов возможны небольшие
// ошибки округления. В самом поиске сравнение всегда строгое.
template<class W>
bool sameDistance(W a, W b, int n) {
    if constexpr (std::numeric_limits<W>::is_integer) {
        return a == b;
    } else {
        const W scale = a > b ? a : b;
        const W tolerance = 4 * n * std::numeric_limits<W>::epsilon();
        return std::abs(a - b) <= scale * tolerance;
    }
}

// Независимо обходим каждую группу со стеком. Ребро между группами
// означает лишнее разделение, повторное начало с той же меткой — слияние.
template<class W>
void checkPartition(const Graph<W>& g, const Components& parts) {
    const int n = g.size();
    if (parts.count < 0 || parts.count > n || parts.label.GetSize() != n)
        throw std::logic_error("Неверный размер разбиения");
    DynamicArray<bool> visited(n);
    DynamicArray<bool> used(parts.count);
    DynamicArray<int> stack(n);
    int groups = 0;
    for (int start = 0; start < n; ++start) {
        if (visited[start])
            continue;
        const int group = parts.label[start];
        if (group < 0 || group >= parts.count || used[group])
            throw std::logic_error("Некорректная или повторная метка компоненты");
        used[group] = true;
        ++groups;

        int top = 0;
        visited[start] = true;
        stack[top++] = start;
        while (top > 0) {
            const int u = stack[--top];
            const MutableArraySequence<Edge<W>>& edges = g.neighbors(u);
            for (int i = 0; i < edges.GetLength(); ++i) {
                const int v = edges[i].to;
                if (parts.label[v] != group)
                    throw std::logic_error("Ребро пересекает границу компонент");
                if (!visited[v]) {
                    visited[v] = true;
                    stack[top++] = v;
                }
            }
        }
    }
    if (groups != parts.count)
        throw std::logic_error("В разбиении есть пустая группа");
}

template<class W>
void checkRoutes(const Graph<W>& g, int source, const Paths<W>& paths, const Components& parts) {
    const int n = g.size();
    if (paths.source != source || paths.distance[source] != W{} || paths.parent[source] != -1)
        throw std::logic_error("Неверные данные исходной вершины");

    // Ищем каждое ребро дерева путей только один раз, даже если его
    // используют маршруты к нескольким целям.
    DynamicArray<W> incoming(n);
    for (int v = 0; v < n; ++v) {
        if (paths.reachable[v] != (parts.label[v] == parts.label[source]))
            throw std::logic_error("Достижимость противоречит разбиению на компоненты");
        if (!paths.reachable[v])
            continue;
        if (v != source)
            incoming[v] = g.weight(v, paths.parent[v]);

        const MutableArraySequence<Edge<W>>& edges = g.neighbors(v);
        for (int i = 0; i < edges.GetLength(); ++i) {
            const Edge<W>& edge = edges[i];
            if (sumFits(paths.distance[v], edge.weight)
                && paths.distance[v] + edge.weight < paths.distance[edge.to])
                throw std::logic_error("Найден переход, улучшающий расстояние");
        }
    }
    for (int v = 0; v < n; ++v) {
        const DynamicArray<int> route = paths.pathTo(v);
        const int length = route.GetSize();
        if (!paths.reachable[v]) {
            if (length != 0)
                throw std::logic_error("Есть маршрут к недостижимой вершине");
            continue;
        }
        if (length == 0 || route[0] != source || route[length - 1] != v)
            throw std::logic_error("Неверные концы маршрута");
        W sum{};
        for (int i = 1; i < length; ++i) {
            const int u = route[i];
            if (paths.parent[u] != route[i - 1] || !sumFits(sum, incoming[u]))
                throw std::logic_error("Нарушена цепочка переходов");
            sum += incoming[u];
        }
        if (sum != paths.distance[v])
            throw std::logic_error("Вес маршрута отличается от расстояния");
    }
}

template<class W>
struct Cell {
    bool connected = false;
    bool finite = false;  // Две другие вершины могут быть связаны только слишком длинным путём.
    W cost{};
};

// Переход через k разбивает путь на две части с промежуточными вершинами до k.
template<class W>
DynamicArray<Cell<W>> floydWarshall(const Graph<W>& g) {
    const int n = g.size();
    DynamicArray<Cell<W>> matrix(n * n);
    for (int u = 0; u < n; ++u) {
        matrix[u * n + u] = {true, true, W{}};
        const MutableArraySequence<Edge<W>>& edges = g.neighbors(u);
        for (int i = 0; i < edges.GetLength(); ++i)
            matrix[u * n + edges[i].to] = {true, true, edges[i].weight};
    }
    for (int k = 0; k < n; ++k) {
        for (int u = 0; u < n; ++u) {
            const Cell<W>& left = matrix[u * n + k];
            if (!left.connected)
                continue;
            for (int v = 0; v < n; ++v) {
                const Cell<W>& right = matrix[k * n + v];
                if (!right.connected)
                    continue;
                Cell<W>& pair = matrix[u * n + v];
                pair.connected = true;
                if (!left.finite || !right.finite || !sumFits(left.cost, right.cost))
                    continue;
                const W cost = left.cost + right.cost;
                if (!pair.finite || cost < pair.cost)
                    pair = {true, true, cost};
            }
        }
    }
    return matrix;
}

template<class W>
void checkReference(const Graph<W>& g, const Paths<W>& paths, const Components& parts) {
    const int n = g.size();
    const DynamicArray<Cell<W>> matrix = floydWarshall(g);
    for (int v = 0; v < n; ++v) {
        const Cell<W>& ref = matrix[paths.source * n + v];
        if (ref.connected != paths.reachable[v])
            throw std::logic_error("Достижимость отличается от эталона");
        if (ref.connected) {
            // При другой расстановке скобок округление может перенести сумму
            // через границу диапазона. Для вещественных весов сверяем её с
            // самой границей при том же допуске. Для целых такой ошибки нет.
            if (!ref.finite && std::numeric_limits<W>::is_integer)
                throw std::logic_error("Эталонное расстояние не помещается в тип веса");
            const W expected = ref.finite ? ref.cost : std::numeric_limits<W>::max();
            if (!sameDistance(expected, paths.distance[v], n))
                throw std::logic_error("Расстояние отличается от эталона");
        }
        for (int u = 0; u < n; ++u) {
            if ((parts.label[u] == parts.label[v]) != matrix[u * n + v].connected)
                throw std::logic_error("Состав компонент отличается от эталона");
        }
    }
}

}  // namespace detail

template<class W>
void verify(const Graph<W>& g, int source) {
    const Components parts = components(g);
    detail::checkPartition(g, parts);
    if (g.size() == 0)
        return;

    const Paths<W> first = shortestPaths(g, source, Algorithm::Dijkstra);
    const Paths<W> second = shortestPaths(g, source, Algorithm::BellmanFord);
    detail::checkRoutes(g, source, first, parts);
    detail::checkRoutes(g, source, second, parts);

    for (int v = 0; v < g.size(); ++v) {
        if (first.reachable[v] != second.reachable[v])
            throw std::logic_error("Алгоритмы расходятся по достижимости");
        if (first.reachable[v] && first.distance[v] != second.distance[v])
            throw std::logic_error("Алгоритмы расходятся по расстояниям");
    }
    if (g.size() <= referenceLimit)
        detail::checkReference(g, first, parts);
}

}  // namespace lab
