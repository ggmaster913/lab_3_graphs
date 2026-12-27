#include "application.h"
#include <gtest/gtest.h>

namespace lab {

TEST(Example, WholeScenarioAndIndependentResult) {
    Graph<double> graph = exampleGraph();
    const Paths<double> before = shortestPaths(graph, 0, Algorithm::Dijkstra);
    EXPECT_EQ(before.distance[2], 3);
    EXPECT_FALSE(before.reachable[3]);
    EXPECT_EQ(describeComponents(components(graph)), "Компонент связности — 2\n1. {A, B, C}\n2. {D}\n");
    graph.addEdge(2, 3, 0);
    EXPECT_THROW(graph.setWeight(3, 2, -1), std::invalid_argument);
    EXPECT_NO_THROW(verify(graph, 0));
    EXPECT_EQ(components(graph).count, 1);
    const Paths<double> after = shortestPaths(graph, 0, Algorithm::BellmanFord);
    EXPECT_EQ(after.distance[3], 3);
    EXPECT_EQ(after.pathTo(3).GetSize(), 4);
    EXPECT_EQ(before.pathTo(3).GetSize(), 0);
    EXPECT_EQ(before.pathTo(0).GetSize(), 1);
}

TEST(Reports, UndirectedEdgesAppearOnceIncludingZero) {
    Graph<double> graph(3);
    graph.addEdge(1, 0, 0);
    EXPECT_EQ(describeGraph(graph), "Вершины (3) A B C\nРёбра (1)\nA — B    0\n");
    EXPECT_EQ(vertexName(25), "Z");
    EXPECT_EQ(vertexName(26), "26");
}

TEST(Reports, CheckLargeAndEmptyGraph) {
    EXPECT_EQ(checkGraph(Graph<double>(), 0), "Проверено. В пустом графе нет компонент.");
    EXPECT_NO_THROW(checkGraph(Graph<double>(81), 80));
    EXPECT_THROW(checkGraph(exampleGraph(), 4), std::out_of_range);
}

} // namespace lab
