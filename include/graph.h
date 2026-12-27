#pragma once

#include "collections/MutableArraySequence.h"
#include <cmath>
#include <stdexcept>
#include <type_traits>

namespace lab {

inline constexpr int maxVertices = 1000;

struct Vertex {
    int id;
};

template<class W>
struct Edge {
    int to;
    W weight;
};

template<class W> struct Generation;
template<class W> class Graph;
template<class W> Graph<W> generate(const Generation<W>& spec);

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
class Graph {
    static_assert(std::is_arithmetic_v<W> && !std::is_same_v<W, bool>,
                  "Для веса нужен целый или вещественный тип");

    DynamicArray<Vertex> vertices;
    DynamicArray<MutableArraySequence<Edge<W>>> adjacent;
    int edges = 0;

    void checkVertex(int u) const {
        if (u < 0 || u >= size()) throw std::out_of_range("Вершины с таким номером нет");
    }

    int position(int u, int v) const {
        checkVertex(u);
        checkVertex(v);
        const MutableArraySequence<Edge<W>>& list = adjacent[u];
        for (int i = 0; i < list.GetLength(); ++i) {
            if (list[i].to == v) return i;
        }
        return -1;
    }

    int requiredPosition(int u, int v) const {
        const int index = position(u, v);
        if (index < 0) throw std::invalid_argument("Такого ребра нет");
        return index;
    }

    // Генератор перечисляет пары ровно один раз и может пропустить поиск дубля.
    friend Graph<W> generate<W>(const Generation<W>& spec);

    void appendPair(int u, int v, W weight) {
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

public:
    explicit Graph(int n = 0) : vertices(detail::checkedSize(n)), adjacent(n) {
        for (int i = 0; i < n; ++i) vertices[i].id = i;
    }

    Graph(const Graph&) = default;

    Graph(Graph&& other) noexcept {
        vertices.Swap(other.vertices);
        adjacent.Swap(other.adjacent);
        edges = other.edges;
        other.edges = 0;
    }

    Graph& operator=(const Graph& other) {
        // До успешного создания обеих копий исходный граф не меняется.
        if (this != &other) *this = Graph(other);
        return *this;
    }

    Graph& operator=(Graph&& other) noexcept {
        if (this == &other) return *this;
        // Временный владелец освободит прежние буферы при выходе.
        Graph previous(static_cast<Graph&&>(*this));
        vertices.Swap(other.vertices);
        adjacent.Swap(other.adjacent);
        edges = other.edges;
        other.edges = 0;
        return *this;
    }

    int size() const { return vertices.GetSize(); }
    int edgeCount() const { return edges; }

    const Vertex& vertex(int u) const {
        checkVertex(u);
        return vertices[u];
    }

    const MutableArraySequence<Edge<W>>& neighbors(int u) const {
        checkVertex(u);
        return adjacent[u];
    }

    void addEdge(int u, int v, W weight) {
        detail::checkWeight(weight);
        if (hasEdge(u, v)) throw std::invalid_argument("Такое ребро уже есть");
        if (u == v) throw std::invalid_argument("Петля недопустима");
        appendPair(u, v, weight);
    }

    void setWeight(int u, int v, W weight) {
        detail::checkWeight(weight);
        const int uv = requiredPosition(u, v);
        const int vu = requiredPosition(v, u);
        adjacent[u][uv].weight = weight;
        adjacent[v][vu].weight = weight;
    }

    void removeEdge(int u, int v) {
        const int uv = requiredPosition(u, v);
        const int vu = requiredPosition(v, u);
        adjacent[u].RemoveAt(uv);
        adjacent[v].RemoveAt(vu);
        --edges;
    }

    bool hasEdge(int u, int v) const {
        return position(u, v) >= 0;
    }

    W weight(int u, int v) const {
        const int index = requiredPosition(u, v);
        return adjacent[u][index].weight;
    }
};

} // namespace lab
