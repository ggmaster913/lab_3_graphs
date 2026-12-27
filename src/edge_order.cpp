#include "edge_order.h"
#include "algorithms.h"
#include "generator.h"

#include <stdexcept>

namespace lab {
namespace {

struct Link {
    int u, v;
    double weight;
};

DynamicArray<Link> extract(const Graph<double>& graph) {
    DynamicArray<Link> links(graph.edgeCount());
    int n = 0;
    for (int u = 0; u < graph.size(); ++u) {
        const Sequence<Edge<double>>& neighbors = graph.neighbors(u);
        for (int i = 0; i < neighbors.GetLength(); ++i) {
            const Edge<double>& edge = neighbors[i];
            if (u < edge.to) links[n++] = {u, edge.to, edge.weight};
        }
    }
    if (n != links.GetSize()) throw std::logic_error("Неверное число рёбер при выгрузке");
    return links;
}

bool before(const Link& a, const Link& b) {
    if (a.weight != b.weight) return a.weight < b.weight;
    if (a.u != b.u) return a.u < b.u;
    return a.v < b.v;
}

// Сортировка слиянием двух половин диапазона [left, right).
void orderLinks(DynamicArray<Link>& links, DynamicArray<Link>& buffer, int left, int right) {
    if (right - left < 2) return;
    const int mid = left + (right - left) / 2;
    orderLinks(links, buffer, left, mid);
    orderLinks(links, buffer, mid, right);
    int a = left;
    int b = mid;
    for (int i = left; i < right; ++i) {
        if (b == right || (a < mid && before(links[a], links[b]))) buffer[i] = links[a++];
        else buffer[i] = links[b++];
    }
    for (int i = left; i < right; ++i) links[i] = buffer[i];
}

// В каждом шаге фиксируем последнюю позицию ещё не перемешанного префикса.
void shuffleLinks(DynamicArray<Link>& links, unsigned seed) {
    detail::RandomStream random(seed);
    for (int i = links.GetSize() - 1; i > 0; --i) {
        const int chosen = random.below(i + 1);
        const Link saved = links[i];
        links[i] = links[chosen];
        links[chosen] = saved;
    }
}

} // namespace

Graph<double> reordered(const Graph<double>& graph, EdgeOrder order, unsigned seed) {
    if (order != EdgeOrder::Ascending && order != EdgeOrder::Descending && order != EdgeOrder::Shuffled)
        throw std::invalid_argument("Неизвестный порядок вставки рёбер");

    DynamicArray<Link> links = extract(graph);
    const int n = links.GetSize();
    DynamicArray<Link> buffer(n);
    orderLinks(links, buffer, 0, n);
    if (order == EdgeOrder::Shuffled) shuffleLinks(links, seed);
    Graph<double> result(graph.size());
    for (int i = 0; i < n; ++i) {
        const Link& edge = links[order == EdgeOrder::Descending ? n - 1 - i : i];
        result.addEdge(edge.u, edge.v, edge.weight);
    }
    return result;
}

void checkSameInput(const Graph<double>& original, const Graph<double>& candidate, int source) {
    if (original.size() != candidate.size() || original.edgeCount() != candidate.edgeCount())
        throw std::logic_error("Изменился размер графа");
    // У простого графа достаточно проверить включение всех пар при равном E.
    const DynamicArray<Link> links = extract(original);
    for (int i = 0; i < links.GetSize(); ++i) {
        const Link& edge = links[i];
        if (!candidate.hasEdge(edge.u, edge.v) || candidate.weight(edge.u, edge.v) != edge.weight ||
            candidate.weight(edge.v, edge.u) != edge.weight)
            throw std::logic_error("Изменились концы или вес ребра");
    }

    // В каждой серии compare дополнительно сверяет оба поиска. Здесь сравниваем
    // между собой два порядка вставки. При равенстве предки могут различаться.
    const Paths<double> a = shortestPaths(original, source, Algorithm::Dijkstra);
    const Paths<double> b = shortestPaths(candidate, source, Algorithm::Dijkstra);
    for (int v = 0; v < original.size(); ++v) {
        if (a.reachable(v) != b.reachable(v) || (a.reachable(v) && a.distance(v) != b.distance(v)))
            throw std::logic_error("При перестановке изменился ответ поиска");
    }
}

} // namespace lab
