#pragma once

#include <cmath>
#include <stdexcept>

namespace lab {
namespace detail {

inline int checkedSize(int n) {
    if (n < 0 || n > maxVertices) {
        throw std::invalid_argument("Допустимое число вершин — от 0 до 1000");
    }
    return n;
}

template<class W>
void checkWeight(W value) {
    if (!std::isfinite(value) || value < 0) {
        throw std::invalid_argument("Вес должен быть конечным и неотрицательным");
    }
}

} // namespace detail

template<class W>
Graph<W>::Graph(int n) : adjacent(detail::checkedSize(n)) {}

template<class W>
Graph<W>::Graph(Graph&& other) noexcept : edges(other.edges) {
    adjacent.Swap(other.adjacent);
    other.edges = 0;
}

template<class W>
Graph<W>& Graph<W>::operator=(Graph&& other) noexcept {
    if (this == &other) return *this;
    // Старые списки освободятся при выходе, а переданный граф останется пустым.
    DynamicArray<MutableArraySequence<Edge<W>>> previous;
    previous.Swap(adjacent);
    adjacent.Swap(other.adjacent);
    edges = other.edges;
    other.edges = 0;
    return *this;
}

template<class W>
int Graph<W>::size() const {
    return adjacent.GetSize();
}

template<class W>
int Graph<W>::edgeCount() const {
    return edges;
}

template<class W>
void Graph<W>::checkVertex(int u) const {
    if (u < 0 || u >= size()) throw std::out_of_range("Вершины с таким номером нет");
}

template<class W>
const Sequence<Edge<W>>& Graph<W>::neighbors(int u) const {
    checkVertex(u);
    return adjacent[u];
}

template<class W>
int Graph<W>::position(int u, int v) const {
    const Sequence<Edge<W>>& list = neighbors(u);
    checkVertex(v);
    for (int i = 0; i < list.GetLength(); ++i) {
        if (list[i].to == v) return i;
    }
    return -1;
}

template<class W>
int Graph<W>::requiredPosition(int u, int v) const {
    const int index = position(u, v);
    if (index < 0) throw std::invalid_argument("Такого ребра нет");
    return index;
}

template<class W>
bool Graph<W>::hasEdge(int u, int v) const {
    return position(u, v) >= 0;
}

template<class W>
W Graph<W>::weight(int u, int v) const {
    const int index = requiredPosition(u, v);
    return adjacent[u][index].weight;
}

template<class W>
void Graph<W>::addEdge(int u, int v, W weight) {
    detail::checkWeight(weight);
    if (hasEdge(u, v)) throw std::invalid_argument("Такое ребро уже есть");
    if (u == v) throw std::invalid_argument("Петля недопустима");
    appendPair(u, v, weight);
}

template<class W>
void Graph<W>::appendPair(int u, int v, W weight) {
    adjacent[u].Append({v, weight});
    try {
        adjacent[v].Append({u, weight});
    } catch (...) {
        // Даже при нехватке памяти не оставляем «половину» связи.
        adjacent[u].RemoveAt(adjacent[u].GetLength() - 1);
        throw;
    }
    ++edges;
}

template<class W>
void Graph<W>::setWeight(int u, int v, W weight) {
    detail::checkWeight(weight);
    const int uv = requiredPosition(u, v);
    const int vu = requiredPosition(v, u);
    adjacent[u][uv].weight = weight;
    adjacent[v][vu].weight = weight;
}

template<class W>
void Graph<W>::removeEdge(int u, int v) {
    const int uv = requiredPosition(u, v);
    const int vu = requiredPosition(v, u);
    adjacent[u].RemoveAt(uv);
    adjacent[v].RemoveAt(vu);
    --edges;
}

} // namespace lab
