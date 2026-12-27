#include "graph.h"
#include <gtest/gtest.h>
#include <limits>

namespace lab {
namespace {

TEST(Graph, SizeAndIsolatedVertices) {
    EXPECT_THROW(Graph<int>(-1), std::invalid_argument);
    EXPECT_THROW(Graph<int>(maxVertices + 1), std::invalid_argument);
    Graph<int> empty;
    EXPECT_EQ(empty.size(), 0);
    EXPECT_THROW(empty.vertex(0), std::out_of_range);
    Graph<int> graph(maxVertices);
    EXPECT_EQ(graph.edgeCount(), 0);
    for (int i = 0; i < graph.size(); ++i) {
        EXPECT_EQ(graph.vertex(i).id, i);
        EXPECT_EQ(graph.neighbors(i).GetLength(), 0);
    }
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
    for (int bad = -1; bad <= 2; bad += 3) {
        EXPECT_THROW(graph.vertex(bad), std::out_of_range);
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
    copy = static_cast<Graph<int>&&>(assigned);
    EXPECT_EQ(copy.weight(1, 2), 3);
    EXPECT_EQ(assigned.size(), 0);
    EXPECT_EQ(assigned.edgeCount(), 0);
}

} // namespace
} // namespace lab
