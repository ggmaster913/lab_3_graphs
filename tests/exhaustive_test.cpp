#include "algorithms.h"
#include <gtest/gtest.h>

using namespace lab;

struct FourVertices {
    int weight[4][4]{};
    int edges = 0;
};

struct Endpoints {
    int u;
    int v;
};

static constexpr Endpoints pairs[] = {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}};

// Каждая цифра в системе счисления с основанием 4 задаёт состояние одной пары.
// Только в тестовой матрице −1 обозначает отсутствие ребра.
static FourVertices decodeGraph(int code) {
    FourVertices input;
    for (int u = 0; u < 4; ++u) input.weight[u][u] = -1;
    for (Endpoints pair : pairs) {
        const int weight = code % 4 - 1;
        code /= 4;
        input.weight[pair.u][pair.v] = weight;
        input.weight[pair.v][pair.u] = weight;
        if (weight >= 0) ++input.edges;
    }
    return input;
}

// Эталон читает только матрицу. Продолжаем каждый простой путь,
// даже если до той же вершины уже доходили дешевле. Глубина не больше 4.
static void enumeratePaths(const FourVertices& input, int u, int cost, bool used[], int best[]) {
    if (best[u] < 0 || cost < best[u]) best[u] = cost;
    used[u] = true;
    for (int v = 0; v < 4; ++v) {
        const int weight = input.weight[u][v];
        if (!used[v] && weight >= 0) enumeratePaths(input, v, cost + weight, used, best);
    }
    used[u] = false;
}

static Graph<int> insertPairs(const FourVertices& input, const int order[]) {
    Graph<int> graph(4);
    for (int i = 0; i < 6; ++i) {
        const Endpoints pair = pairs[order[i]];
        const int weight = input.weight[pair.u][pair.v];
        if (weight >= 0) graph.addEdge(pair.u, pair.v, weight);
    }
    return graph;
}

static void checkRoute(const FourVertices& input, const Paths<int>& answer, int target, int best) {
    ASSERT_EQ(answer.reachable(target), best >= 0);
    const DynamicArray<int> path = answer.pathTo(target);
    if (best < 0) {
        ASSERT_EQ(path.GetSize(), 0);
        return;
    }
    ASSERT_EQ(answer.distance(target), best);
    ASSERT_GT(path.GetSize(), 0);
    ASSERT_LE(path.GetSize(), 4);
    ASSERT_EQ(path[0], answer.source());
    ASSERT_EQ(path[path.GetSize() - 1], target);

    bool used[4]{};
    int total = 0;
    for (int i = 0; i < path.GetSize(); ++i) {
        const int v = path[i];
        ASSERT_GE(v, 0);
        ASSERT_LT(v, 4);
        ASSERT_FALSE(used[v]);
        used[v] = true;
        if (i > 0) {
            const int weight = input.weight[path[i - 1]][v];
            ASSERT_GE(weight, 0);
            total += weight;
        }
    }
    ASSERT_EQ(total, best);
}

struct Coverage {
    int searches = 0;
    int targets = 0;
};

static void checkAllSources(const FourVertices& input, const Graph<int>& graph, Coverage& checked) {
    const Algorithm methods[] = {Algorithm::Dijkstra, Algorithm::BellmanFord};
    const Components groups = components(graph);
    ASSERT_EQ(groups.size(), 4);
    int expectedGroups = 0;
    for (int source = 0; source < 4; ++source) {
        SCOPED_TRACE(testing::Message() << "Источник " << source);
        int best[4] = {-1, -1, -1, -1};
        bool used[4]{};
        enumeratePaths(input, source, 0, used, best);

        // Каждую компоненту учитываем по наименьшему номеру её вершины.
        bool first = true;
        for (int v = 0; v < source; ++v) {
            if (best[v] >= 0) first = false;
        }
        if (first) ++expectedGroups;
        ASSERT_GE(groups.label(source), 0);
        ASSERT_LT(groups.label(source), groups.count());

        for (Algorithm method : methods) {
            SCOPED_TRACE(method == Algorithm::Dijkstra ? "Дейкстра" : "Беллман — Форд");
            const Paths<int> answer = shortestPaths(graph, source, method);
            ++checked.searches;
            ASSERT_EQ(answer.source(), source);
            ASSERT_EQ(answer.size(), 4);
            for (int v = 0; v < 4; ++v) {
                SCOPED_TRACE(testing::Message() << "Цель " << v);
                ASSERT_EQ(groups.label(v) == groups.label(source), best[v] >= 0);
                ASSERT_NO_FATAL_FAILURE(checkRoute(input, answer, v, best[v]));
                ++checked.targets;
            }
        }
    }
    ASSERT_EQ(groups.count(), expectedGroups);
}

TEST(Exhaustive, FourVerticesAllWeights) {
    const int orders[3][6] = {{0, 1, 2, 3, 4, 5}, {5, 4, 3, 2, 1, 0}, {2, 1, 0, 5, 4, 3}};
    Coverage checked;
    for (int code = 0; code < 4096; ++code) {
        const FourVertices input = decodeGraph(code);
        for (int order = 0; order < 3; ++order) {
            SCOPED_TRACE(testing::Message() << "Код " << code << ", порядок " << order);
            const Graph<int> graph = insertPairs(input, orders[order]);
            ASSERT_EQ(graph.edgeCount(), input.edges);
            ASSERT_NO_FATAL_FAILURE(checkAllSources(input, graph, checked));
        }
    }
    EXPECT_EQ(checked.searches, 98304);
    EXPECT_EQ(checked.targets, 393216);
}
