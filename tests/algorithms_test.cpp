#include "algorithms.h"
#include "generator.h"

#include <gtest/gtest.h>
#include <limits>
#include <sstream>

namespace lab {

// GoogleTest использует это представление параметра в именах тестов CTest.
void PrintTo(Algorithm algorithm, std::ostream* out) {
    *out << (algorithm == Algorithm::Dijkstra ? "Dijkstra" : "BellmanFord");
}

namespace {

Graph<int> campus() {
    Graph<int> graph(4);
    graph.addEdge(0, 1, 2);
    graph.addEdge(1, 2, 1);
    graph.addEdge(0, 2, 7);
    return graph;
}

bool hasLine(const std::ostringstream& trace, const std::string& expected) {
    std::istringstream input(trace.str());
    std::string line;
    while (std::getline(input, line)) {
        if (line == expected)
            return true;
    }
    return false;
}

// Каждый сценарий выполняется отдельно с обоими способами поиска.
class Search : public testing::TestWithParam<Algorithm> {};

TEST_P(Search, CampusBeforeAndAfterZeroEdge) {
    Graph<int> g = campus();
    const Paths<int> before = shortestPaths(g, 0, GetParam());
    EXPECT_EQ(before.distance[0], 0);
    EXPECT_EQ(before.distance[1], 2);
    EXPECT_EQ(before.distance[2], 3);
    EXPECT_FALSE(before.reachable[3]);
    EXPECT_EQ(before.pathTo(3).GetSize(), 0);

    const DynamicArray<int> path = before.pathTo(2);
    ASSERT_EQ(path.GetSize(), 3);
    EXPECT_EQ(path[0], 0);
    EXPECT_EQ(path[1], 1);
    EXPECT_EQ(path[2], 2);
    EXPECT_EQ(g.weight(0, 2), 7);

    g.addEdge(2, 3, 0);
    const Paths<int> after = shortestPaths(g, 0, GetParam());
    ASSERT_TRUE(after.reachable[3]);
    EXPECT_EQ(after.distance[3], 3);
    EXPECT_EQ(after.pathTo(3).GetSize(), 4);
    EXPECT_FALSE(before.reachable[3]);

    EXPECT_THROW(g.setWeight(2, 3, -1), std::invalid_argument);
    EXPECT_EQ(g.weight(3, 2), 0);
    const Paths<int> repeated = shortestPaths(g, 0, GetParam());
    ASSERT_TRUE(repeated.reachable[3]);
    EXPECT_EQ(repeated.distance[3], 3);
}

TEST_P(Search, BothDirectionsAndLastPossiblePass) {
    const Graph<int> chain = generate<int>({Topology::Chain, 9, -1, 5, 2, 2});
    const Paths<int> back = shortestPaths(chain, 8, GetParam());
    const DynamicArray<int> route = back.pathTo(0);
    ASSERT_EQ(route.GetSize(), 9);
    for (int i = 0; i < chain.size(); ++i) {
        EXPECT_EQ(route[i], 8 - i);
        EXPECT_EQ(back.distance[8 - i], i * 2);
    }
}

TEST_P(Search, SingletonAndInvalidVertices) {
    const Graph<int> one(1);
    const Paths<int> paths = shortestPaths(one, 0, GetParam());
    const DynamicArray<int> route = paths.pathTo(0);
    ASSERT_EQ(route.GetSize(), 1);
    EXPECT_EQ(route[0], 0);
    EXPECT_TRUE(paths.reachable[0]);
    EXPECT_EQ(paths.distance[0], 0);
    EXPECT_EQ(paths.parent[0], -1);
    EXPECT_THROW(paths.pathTo(-1), std::out_of_range);
    EXPECT_THROW(paths.pathTo(1), std::out_of_range);
    EXPECT_THROW(shortestPaths(Graph<int>(), 0, GetParam()), std::out_of_range);
    EXPECT_THROW(shortestPaths(one, -1, GetParam()), std::out_of_range);
    EXPECT_THROW(shortestPaths(one, 1, GetParam()), std::out_of_range);
}

TEST_P(Search, ZeroCycleHasNoParentCycle) {
    Graph<double> g(4);
    g.addEdge(3, 2, 0.125);
    g.addEdge(2, 1, 0.0);
    g.addEdge(1, 0, 0.0);
    g.addEdge(0, 2, 0.0);
    const Paths<double> result = shortestPaths(g, 3, GetParam());
    for (int v = 0; v < 3; ++v) {
        EXPECT_TRUE(result.reachable[v]);
        EXPECT_DOUBLE_EQ(result.distance[v], 0.125);
        EXPECT_LE(result.pathTo(v).GetSize(), 3);
    }
}

TEST_P(Search, MaximumIsAValidDistance) {
    constexpr int limit = std::numeric_limits<int>::max();
    Graph<int> g(4);
    g.addEdge(0, 1, limit);
    g.addEdge(1, 2, 0);
    const Paths<int> paths = shortestPaths(g, 0, GetParam());
    EXPECT_EQ(paths.distance[2], limit);
    EXPECT_TRUE(paths.reachable[2]);
    EXPECT_FALSE(paths.reachable[3]);
    g.setWeight(1, 2, 1);
    EXPECT_THROW(shortestPaths(g, 0, GetParam()), std::overflow_error);

    // Через 1 сумма слишком велика, через 3 кратчайший путь представим.
    g.addEdge(0, 3, limit);
    g.addEdge(3, 2, 0);
    const Paths<int> alternate = shortestPaths(g, 0, GetParam());
    EXPECT_TRUE(alternate.reachable[2]);
    EXPECT_EQ(alternate.distance[2], limit);
    EXPECT_EQ(alternate.parent[2], 3);
}

TEST_P(Search, RealOverflowIsNotUnreachability) {
    Graph<double> g(3);
    g.addEdge(0, 1, std::numeric_limits<double>::max());
    g.addEdge(1, 2, 1.0);
    EXPECT_THROW(shortestPaths(g, 0, GetParam()), std::overflow_error);
    EXPECT_THROW(shortestPaths(g, 2, GetParam()), std::overflow_error);
}

TEST_P(Search, TraceShowsInitialEstimateAndImprovement) {
    std::ostringstream trace;
    const Paths<int> paths = shortestPaths(campus(), 0, GetParam(), &trace);
    EXPECT_EQ(paths.distance[2], 3);
    EXPECT_TRUE(hasLine(trace, "  A → C   0 + 7 = 7"));
    EXPECT_TRUE(hasLine(trace, "  B → C   2 + 1 = 3 (было 7)"));
}

INSTANTIATE_TEST_SUITE_P(Methods, Search,
                         testing::Values(Algorithm::Dijkstra, Algorithm::BellmanFord));

TEST(Paths, OwnsDataAndGuardsAgainstCorruption) {
    Paths<int> saved = shortestPaths(campus(), 0, Algorithm::Dijkstra);
    Paths<int> copy = saved;
    saved.parent[1] = 2;
    EXPECT_THROW(saved.pathTo(2), std::logic_error);
    saved.parent[1] = -1;
    EXPECT_THROW(saved.pathTo(2), std::logic_error);
    EXPECT_EQ(copy.pathTo(2).GetSize(), 3);
    EXPECT_THROW(shortestPaths(campus(), 0, static_cast<Algorithm>(42)), std::invalid_argument);
}

TEST(Components, CampusAndIsolatedVertices) {
    Graph<int> g = campus();
    std::ostringstream trace;
    const Components before = components(g, &trace);
    EXPECT_EQ(before.count, 2);
    EXPECT_EQ(before.label[0], before.label[1]);
    EXPECT_EQ(before.label[0], before.label[2]);
    EXPECT_NE(before.label[0], before.label[3]);
    EXPECT_TRUE(hasLine(trace, "Компонента 2, начало D"));

    g.addEdge(2, 3, 0);
    EXPECT_EQ(components(g).count, 1);
    g.removeEdge(3, 2);
    EXPECT_EQ(components(g).count, 2);
    EXPECT_EQ(components(Graph<int>(0)).count, 0);
    EXPECT_EQ(components(Graph<int>(1)).count, 1);
    EXPECT_EQ(components(Graph<int>(9)).count, 9);
}

TEST(Components, EntireChainAndWideFrontier) {
    const Graph<int> chain = generate<int>({Topology::Chain, maxVertices, -1, 0, 0, 0});
    const Graph<int> star = generate<int>({Topology::Star, maxVertices, -1, 0, 0, 0});
    EXPECT_EQ(components(chain).count, 1);
    EXPECT_EQ(components(star).count, 1);
}

} // namespace
} // namespace lab
