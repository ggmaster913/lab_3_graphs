#pragma once

#include "collections/MutableArraySequence.h"
#include <type_traits>

namespace lab {

inline constexpr int maxVertices = 1000;

template<class W>
struct Edge {
    int to;
    W weight;
};

template<class W> struct Generation;
template<class W> class Graph;
template<class W> Graph<W> generate(const Generation<W>& spec);

template<class W>
class Graph {
    static_assert(std::is_arithmetic_v<W> && !std::is_same_v<W, bool>,
                  "Для веса нужен целый или вещественный тип");

public:
    explicit Graph(int n = 0);
    Graph(const Graph&) = default;
    Graph& operator=(const Graph&) = default;
    Graph(Graph&& other) noexcept;
    Graph& operator=(Graph&& other) noexcept;

    int size() const;
    int edgeCount() const;
    void checkVertex(int u) const;

    // Список принадлежит графу. Через эту ссылку его можно только читать.
    const Sequence<Edge<W>>& neighbors(int u) const;
    bool hasEdge(int u, int v) const;
    W weight(int u, int v) const;

    void addEdge(int u, int v, W weight);
    void setWeight(int u, int v, W weight);
    void removeEdge(int u, int v);

private:
    // Номер вершины — индекс её списка, даже если список пуст.
    DynamicArray<MutableArraySequence<Edge<W>>> adjacent;
    int edges = 0;  // Сумма длин всех списков равна 2E.

    int position(int u, int v) const;
    int requiredPosition(int u, int v) const;

    // Генератор перечисляет пары ровно один раз и может пропустить поиск дубля.
    friend Graph<W> generate<W>(const Generation<W>& spec);
    void appendPair(int u, int v, W weight);
};

} // namespace lab

#include "graph.tpp"
