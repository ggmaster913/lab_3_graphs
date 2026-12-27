#include "generator.h"
#include <gtest/gtest.h>
#include <limits>

using namespace lab;

TEST(Generator, EmptyAndOneVertexForEveryTopology) {
    for (int n = 0; n <= 1; ++n) {
        EXPECT_EQ(generate<int>({Topology::Chain, n, -1, 0, 0, 1}).edgeCount(), 0);
        EXPECT_EQ(generate<int>({Topology::Star, n, -1, 0, 0, 1}).edgeCount(), 0);
        EXPECT_EQ(generate<int>({Topology::Complete, n, -1, 0, 0, 1}).edgeCount(), 0);
        EXPECT_EQ(generate<int>({Topology::Random, n, 0, 0, 0, 1}).edgeCount(), 0);
        EXPECT_THROW(generate<int>({Topology::Random, n, 1, 0, 0, 1}), std::invalid_argument);
    }
}

TEST(Generator, DeterministicShapesAndConstantWeights) {
    const int n = 10;
    Graph<int> chain = generate<int>({Topology::Chain, n, -1, 1, 7, 7});
    Graph<int> star = generate<int>({Topology::Star, n, -1, 1, 0, 0});
    Graph<int> complete = generate<int>({Topology::Complete, n, -1, 1, 2, 2});
    EXPECT_EQ(chain.edgeCount(), n - 1);
    EXPECT_EQ(star.edgeCount(), n - 1);
    EXPECT_EQ(complete.edgeCount(), n * (n - 1) / 2);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            EXPECT_EQ(chain.hasEdge(u, v), v == u + 1);
            if (v == u + 1) EXPECT_EQ(chain.weight(v, u), 7);
            EXPECT_EQ(star.hasEdge(u, v), u == 0);
            if (u == 0) EXPECT_EQ(star.weight(v, u), 0);
            EXPECT_EQ(complete.weight(u, v), 2);
        }
    }
}

static void checkGeneratedPairs(const Graph<int>& graph, int expectedEdges) {
    int pairs = 0;
    int entries = 0;
    for (int u = 0; u < graph.size(); ++u) {
        ASSERT_FALSE(graph.hasEdge(u, u));
        entries += graph.neighbors(u).GetLength();
        for (int v = u + 1; v < graph.size(); ++v) {
            ASSERT_EQ(graph.hasEdge(u, v), graph.hasEdge(v, u));
            if (!graph.hasEdge(u, v)) continue;
            ++pairs;
            ASSERT_EQ(graph.weight(u, v), graph.weight(v, u));
            ASSERT_GE(graph.weight(u, v), 0);
            ASSERT_LE(graph.weight(u, v), 3);
        }
    }
    ASSERT_EQ(entries, expectedEdges * 2);
    ASSERT_EQ(pairs, expectedEdges);
}

TEST(Generator, EveryPossibleEdgeCountOnSmallGraphs) {
    for (int n = 2; n <= 10; ++n) {
        for (int e = 0; e <= n * (n - 1) / 2; ++e) {
            SCOPED_TRACE(testing::Message() << "V=" << n << ", E=" << e);
            const Graph<int> graph = generate<int>({Topology::Random, n, e, 23, 0, 3});
            ASSERT_EQ(graph.size(), n);
            ASSERT_EQ(graph.edgeCount(), e);
            checkGeneratedPairs(graph, e);
        }
    }
}

TEST(Generator, RepeatSeedAndChangeWeightRange) {
    Generation<double> spec{Topology::Random, 24, 50, 0, 0.125, 1.5};
    Graph<double> first = generate(spec);
    Graph<double> second = generate(spec);
    spec.low = spec.high = 0;
    Graph<double> zeros = generate(spec);
    ++spec.seed;
    Graph<double> changed = generate(spec);
    bool differentPairs = false;
    bool differentWeights = false;
    double initialWeight = -1;
    for (int u = 0; u < spec.vertices; ++u) {
        for (int v = u + 1; v < spec.vertices; ++v) {
            ASSERT_EQ(first.hasEdge(u, v), second.hasEdge(u, v));
            ASSERT_EQ(first.hasEdge(u, v), zeros.hasEdge(u, v));
            if (first.hasEdge(u, v) != changed.hasEdge(u, v)) differentPairs = true;
            if (!first.hasEdge(u, v)) continue;
            const double weight = first.weight(u, v);
            if (initialWeight < 0) initialWeight = weight;
            if (initialWeight != weight) differentWeights = true;
            EXPECT_EQ(weight, second.weight(u, v));
            EXPECT_GE(weight, 0.125);
            EXPECT_LE(weight, 1.5);
            EXPECT_EQ(zeros.weight(u, v), 0);
        }
    }
    EXPECT_TRUE(differentPairs);
    EXPECT_TRUE(differentWeights);
}

TEST(Generator, EdgeCountLimitsAtMaximumSize) {
    const int n = maxVertices;
    const int maximum = n * (n - 1) / 2;
    const Graph<int> empty = generate<int>({Topology::Random, n, 0, 12, 0, 1});
    const Graph<int> full = generate<int>({Topology::Random, n, maximum, 12, 0, 1});

    EXPECT_EQ(empty.edgeCount(), 0);
    EXPECT_EQ(full.edgeCount(), maximum);
    for (int u = 0; u < n; ++u) {
        ASSERT_EQ(empty.neighbors(u).GetLength(), 0);
        ASSERT_EQ(full.neighbors(u).GetLength(), n - 1);
    }
    EXPECT_THROW(generate<int>({Topology::Random, n, maximum + 1, 12, 0, 1}),
                 std::invalid_argument);
}

TEST(Generator, AlmostCompleteAtMaximumSize) {
    const int n = maxVertices;
    const int count = n * (n - 1) / 2 - 1;
    Graph<int> graph = generate<int>({Topology::Random, n, count, 56, 1, 1});
    ASSERT_EQ(graph.edgeCount(), count);
    int missing = 0;
    for (int u = 0; u < n; ++u) {
        const int degree = graph.neighbors(u).GetLength();
        ASSERT_GE(degree, n - 2);
        ASSERT_LE(degree, n - 1);
        missing += n - 1 - degree;
    }
    EXPECT_EQ(missing, 2);
}

TEST(Generator, MaximumWeightsAndSeed) {
    constexpr unsigned seed = std::numeric_limits<unsigned>::max();
    constexpr int high = std::numeric_limits<int>::max();
    constexpr double limit = std::numeric_limits<double>::max();
    Graph<int> integral = generate<int>({Topology::Chain, 20, -1, seed, 0, high});
    Graph<double> real = generate<double>({Topology::Star, 20, -1, seed, limit / 2, limit});
    for (int i = 1; i < 20; ++i) {
        EXPECT_GE(integral.weight(i, i - 1), 0);
        EXPECT_GE(real.weight(0, i), limit / 2);
        EXPECT_LE(real.weight(0, i), limit);
    }
}

TEST(Generator, InvalidParametersDoNotReplacePreviousGraph) {
    Graph<double> graph(2);
    graph.addEdge(0, 1, 0.5);
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Generation<double> invalid[] = {
        {Topology::Chain, -1, -1, 1, 0, 1},
        {Topology::Star, maxVertices + 1, -1, 1, 0, 1},
        {Topology::Complete, 4, 6, 1, 0, 1},
        {Topology::Random, 4, -1, 1, 0, 1},
        {Topology::Random, 4, 7, 1, 0, 1},
        {Topology::Random, 3, 0, 1, 1, 0},
        {Topology::Random, 3, 0, 1, -1, 4},
        {Topology::Random, 3, 0, 1, 0, inf},
        {Topology::Random, 3, 0, 1, nan, 2},
        {static_cast<Topology>(10), 3, -1, 1, 0, 2}
    };
    for (const Generation<double>& spec : invalid) {
        EXPECT_THROW(graph = generate(spec), std::invalid_argument);
        ASSERT_EQ(graph.size(), 2);
        ASSERT_EQ(graph.edgeCount(), 1);
        ASSERT_EQ(graph.weight(0, 1), 0.5);
    }
}
