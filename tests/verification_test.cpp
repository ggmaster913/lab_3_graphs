#include "generator.h"
#include "verification.h"

#include <gtest/gtest.h>
#include <limits>

using namespace lab;

TEST(Verification, EverySourceOnRandomGraphs) {
    for (int n = 1; n <= 10; ++n) {
        const int maxEdges = n * (n - 1) / 2;
        for (int e = 0; e <= maxEdges; ++e) {
            const unsigned seed = 173u * n + e;
            const Graph<int> g = generate<int>({Topology::Random, n, e, seed, 0, 4});
            for (int src = 0; src < n; ++src) {
                SCOPED_TRACE(testing::Message() << "V=" << n << " E=" << e << " s=" << src);
                EXPECT_NO_THROW(verify(g, src));
            }
        }
    }
}

TEST(Verification, FractionalWeightsAtReferenceLimit) {
    const Graph<double> g = generate<double>(
        {Topology::Random, referenceLimit, 392, 812, 0.01, 7.8});
    EXPECT_NO_THROW(verify(g, 5));
    EXPECT_NO_THROW(verify(g, 61));
}

TEST(Verification, EqualCostsWithDifferentRoutes) {
    Graph<int> g(4);
    g.addEdge(0, 1, 2);
    g.addEdge(0, 2, 1);
    g.addEdge(1, 3, 0);
    g.addEdge(2, 3, 1);
    const Paths<int> dijkstra = shortestPaths(g, 0, Algorithm::Dijkstra);
    const Paths<int> bellman = shortestPaths(g, 0, Algorithm::BellmanFord);
    EXPECT_EQ(dijkstra.distance(3), 2);
    EXPECT_EQ(bellman.distance(3), 2);
    EXPECT_NE(dijkstra.parent(3), bellman.parent(3));
    EXPECT_NO_THROW(verify(g, 0));
}

TEST(Verification, EmptyAndLargeGraphs) {
    EXPECT_NO_THROW(verify(Graph<int>(), 0));
    EXPECT_THROW(verify(Graph<int>(1), 1), std::out_of_range);
    Graph<int> chain = generate<int>({Topology::Chain, referenceLimit + 1, -1, 17, 0, 1});
    EXPECT_NO_THROW(verify(chain, referenceLimit));
    chain.removeEdge(0, 1);
    EXPECT_NO_THROW(verify(chain, 0));
}

TEST(Verification, ConnectivitySurvivesOverflowBetweenOtherVertices) {
    Graph<int> g(3);
    g.addEdge(0, 1, std::numeric_limits<int>::max());
    g.addEdge(0, 2, std::numeric_limits<int>::max());
    EXPECT_NO_THROW(verify(g, 0));
    EXPECT_THROW(verify(g, 1), std::overflow_error);

    // Поиск считает (1 + половина) + половина, Флойд — 1 + (половина + половина).
    const double half = std::numeric_limits<double>::max() / 2;
    Graph<double> rounded(4);
    rounded.addEdge(0, 2, 1.0);
    rounded.addEdge(2, 1, half);
    rounded.addEdge(1, 3, half);
    EXPECT_NO_THROW(verify(rounded, 0));
    EXPECT_THROW(verify(rounded, 3), std::overflow_error);
}

TEST(Verification, DetectsMergedAndSplitGroups) {
    Graph<int> g(4);
    g.addEdge(0, 1, 0);
    g.addEdge(2, 3, 0);
    const Components separate = components(g);

    g.addEdge(1, 2, 0);
    EXPECT_THROW(detail::checkPartition(g, separate), std::logic_error);

    const Components joined = components(g);
    g.removeEdge(1, 2);
    EXPECT_THROW(detail::checkPartition(g, joined), std::logic_error);
}

TEST(Verification, DetectsInvalidDistanceRouteAndReachability) {
    Graph<int> g(3);
    g.addEdge(0, 1, 2);
    g.addEdge(1, 2, 1);
    g.addEdge(0, 2, 7);
    const Components parts = components(g);
    const Paths<int> paths = shortestPaths(g, 0, Algorithm::Dijkstra);

    // Намеренно проверяем старый снимок после изменения графа.
    g.setWeight(1, 2, 2);
    EXPECT_THROW(detail::checkReference(g, paths, parts), std::logic_error);
    EXPECT_THROW(detail::checkRoutes(g, 0, paths, parts), std::logic_error);

    g.setWeight(0, 2, 1);
    EXPECT_THROW(detail::checkRoutes(g, 0, paths, parts), std::logic_error);

    g.removeEdge(0, 2);
    g.removeEdge(1, 2);
    const Components separate = components(g);
    EXPECT_THROW(detail::checkReference(g, paths, separate), std::logic_error);
    EXPECT_THROW(detail::checkRoutes(g, 0, paths, separate), std::logic_error);
}
