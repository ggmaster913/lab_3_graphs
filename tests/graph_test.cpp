#include "graph.h"
#include <gtest/gtest.h>
#include <limits>
#include <utility>

using namespace lab;

TEST(Graph, SizeAndIsolatedVertices) {
    EXPECT_THROW(Graph<int>(-1), std::invalid_argument);
    EXPECT_THROW(Graph<int>(maxVertices + 1), std::invalid_argument);
    Graph<int> empty;
    EXPECT_EQ(empty.size(), 0);
    EXPECT_THROW(empty.checkVertex(0), std::out_of_range);
    Graph<int> graph(maxVertices);
    EXPECT_EQ(graph.edgeCount(), 0);
    for (int i = 0; i < graph.size(); ++i) {
        EXPECT_NO_THROW(graph.checkVertex(i));
        EXPECT_EQ(graph.neighbors(i).GetLength(), 0);
    }
}

static void checkSymmetryAndDegrees(const Graph<int>& graph) {
    int total = 0;
    for (int u = 0; u < graph.size(); ++u) {
        const Sequence<Edge<int>>& list = graph.neighbors(u);
        total += list.GetLength();
        for (int i = 0; i < list.GetLength(); ++i) {
            const Edge<int>& edge = list[i];
            ASSERT_NE(edge.to, u);
            ASSERT_TRUE(graph.hasEdge(edge.to, u));
            EXPECT_EQ(graph.weight(edge.to, u), edge.weight);
        }
    }
    EXPECT_EQ(total, 2 * graph.edgeCount());
}

TEST(Graph, DegreeSumAfterEditsAndRejections) {
    Graph<int> graph(4);
    graph.addEdge(2, 0, 7);
    graph.addEdge(0, 1, 2);
    graph.addEdge(1, 2, 1);
    checkSymmetryAndDegrees(graph);

    graph.setWeight(0, 2, 0);
    EXPECT_THROW(graph.addEdge(0, 1, 3), std::invalid_argument);
    EXPECT_THROW(graph.removeEdge(2, 3), std::invalid_argument);
    checkSymmetryAndDegrees(graph);

    graph.removeEdge(0, 2);
    checkSymmetryAndDegrees(graph);
}

TEST(Graph, EditBothDirectionsAndPreserveZero) {
    Graph<int> graph(4);
    graph.addEdge(0, 1, 2);
    graph.addEdge(1, 2, 1);
    graph.addEdge(0, 2, 7);
    EXPECT_FALSE(graph.hasEdge(2, 3));
    EXPECT_THROW(graph.weight(3, 2), std::invalid_argument);
    graph.addEdge(2, 3, 0);
    ASSERT_EQ(graph.edgeCount(), 4);
    EXPECT_TRUE(graph.hasEdge(3, 2));
    EXPECT_EQ(graph.weight(2, 3), 0);
    EXPECT_THROW(graph.setWeight(3, 2, -1), std::invalid_argument);
    EXPECT_EQ(graph.weight(2, 3), 0);
    EXPECT_EQ(graph.weight(3, 2), 0);
    graph.setWeight(2, 1, 5);
    EXPECT_EQ(graph.weight(1, 2), 5);
    EXPECT_EQ(graph.weight(2, 1), 5);
    graph.removeEdge(2, 1);
    EXPECT_FALSE(graph.hasEdge(1, 2));
    EXPECT_FALSE(graph.hasEdge(2, 1));
    EXPECT_EQ(graph.edgeCount(), 3);
    EXPECT_EQ(graph.neighbors(2).GetLength(), 2);
    EXPECT_EQ(graph.neighbors(1).GetLength(), 1);
    EXPECT_EQ(graph.weight(0, 2), 7);
    EXPECT_EQ(graph.weight(2, 3), 0);
}

TEST(Graph, RejectInvalidVerticesAtEveryEntry) {
    Graph<int> graph(2);
    graph.addEdge(0, 1, 4);
    const int invalid[] = {-1, graph.size()};
    for (int bad : invalid) {
        EXPECT_THROW(graph.checkVertex(bad), std::out_of_range);
        EXPECT_THROW(graph.neighbors(bad), std::out_of_range);
        EXPECT_THROW(graph.addEdge(bad, 0, 3), std::out_of_range);
        EXPECT_THROW(graph.setWeight(1, bad, 3), std::out_of_range);
        EXPECT_THROW(graph.removeEdge(bad, 1), std::out_of_range);
        EXPECT_THROW(graph.hasEdge(0, bad), std::out_of_range);
        EXPECT_THROW(graph.weight(bad, 0), std::out_of_range);
    }
    EXPECT_EQ(graph.edgeCount(), 1);
    EXPECT_EQ(graph.weight(0, 1), 4);
}

TEST(Graph, InvalidEditsAreAtomic) {
    Graph<double> graph(3);
    graph.addEdge(0, 1, 2.5);
    EXPECT_THROW(graph.addEdge(0, 0, 0), std::invalid_argument);
    EXPECT_THROW(graph.addEdge(1, 0, 8), std::invalid_argument);
    EXPECT_THROW(graph.addEdge(0, 1, 0), std::invalid_argument);
    EXPECT_THROW(graph.setWeight(1, 2, 0), std::invalid_argument);
    EXPECT_THROW(graph.removeEdge(2, 0), std::invalid_argument);
    EXPECT_THROW(graph.addEdge(1, 2, -1), std::invalid_argument);
    EXPECT_THROW(graph.addEdge(0, 2, std::numeric_limits<double>::infinity()), std::invalid_argument);
    EXPECT_THROW(graph.setWeight(0, 1, std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
    EXPECT_EQ(graph.edgeCount(), 1);
    EXPECT_EQ(graph.neighbors(2).GetLength(), 0);
    EXPECT_DOUBLE_EQ(graph.weight(1, 0), 2.5);
    EXPECT_DOUBLE_EQ(graph.weight(0, 1), 2.5);
}

TEST(Graph, CopyAndMoveKeepOwnersIndependent) {
    Graph<int> original(3);
    original.addEdge(1, 2, 8);
    Graph<int> copy = original;
    copy.removeEdge(1, 2);
    Graph<int> assigned;
    assigned = original;
    assigned.setWeight(2, 1, 3);
    EXPECT_EQ(original.weight(1, 2), 8);
    EXPECT_EQ(copy.edgeCount(), 0);
    copy = std::move(assigned);
    EXPECT_EQ(copy.weight(1, 2), 3);
    EXPECT_EQ(assigned.size(), 0);
    EXPECT_EQ(assigned.edgeCount(), 0);
}
