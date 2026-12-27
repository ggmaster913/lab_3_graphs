#include "application.h"
#include "edge_order.h"

#include <gtest/gtest.h>

using namespace lab;

TEST(Measurement, HasInputMetadataAndDoesNotMutateGraph) {
    const Graph<double> graph = exampleGraph();
    const std::string before = describeGraph(graph);
    const Timing result = compare(graph, 2, 3);
    EXPECT_EQ(result.vertices, 4);
    EXPECT_EQ(result.edges, 3);
    EXPECT_EQ(result.source, 2);
    EXPECT_EQ(result.repeats, 3);
    EXPECT_EQ(result.reachable, 3);
    EXPECT_EQ(result.componentCount, 2);
    EXPECT_GE(result.dijkstraUs, 0);
    EXPECT_GE(result.bellmanUs, 0);
    EXPECT_GE(result.bfsUs, 0);
    EXPECT_EQ(describeGraph(graph), before);
}

TEST(Measurement, CountsActualPassesIncludingTheStableOne) {
    const Graph<double> chain = generate<double>({Topology::Chain, 9, -1, 0, 1, 1});
    EXPECT_EQ(compare(chain, 0, 1).passes, 2);
    EXPECT_EQ(compare(chain, 8, 1).passes, 8);
    EXPECT_EQ(compare(Graph<double>(1), 0, 1).passes, 0);
    const Timing isolated = compare(Graph<double>(9), 4, 1);
    EXPECT_EQ(isolated.passes, 1);
    EXPECT_EQ(isolated.reachable, 1);
    EXPECT_EQ(isolated.componentCount, 9);
}

TEST(Measurement, EvenMedianUsesBothCentralSamples) {
    const Timing result = compare(exampleGraph(), 0, 2);
    ASSERT_EQ(result.samples.GetSize(), 2);
    const Sample& a = result.samples[0];
    const Sample& b = result.samples[1];
    EXPECT_DOUBLE_EQ(result.dijkstraUs, (a.dijkstraUs + b.dijkstraUs) / 2);
    EXPECT_DOUBLE_EQ(result.bellmanUs, (a.bellmanUs + b.bellmanUs) / 2);
    EXPECT_DOUBLE_EQ(result.bfsUs, (a.bfsUs + b.bfsUs) / 2);
}

TEST(Measurement, RejectInvalidRequestsAndReportWriteFailure) {
    EXPECT_THROW(compare(exampleGraph(), 0, 0), std::invalid_argument);
    EXPECT_THROW(compare(exampleGraph(), 0, 102), std::invalid_argument);
    EXPECT_THROW(compare(Graph<double>(), 0), std::out_of_range);
    EXPECT_THROW(compare(exampleGraph(), 4), std::out_of_range);
    EXPECT_THROW(exportTiming(Timing{}, "."), std::runtime_error);
}

TEST(EdgeOrder, RejectsUnknownOrder) {
    const Graph<double> graph(1);
    EXPECT_THROW(reordered(graph, static_cast<EdgeOrder>(99), 17), std::invalid_argument);
}

TEST(EdgeOrder, WeightThenEndpointsAndExactReverse) {
    Graph<double> graph(5);
    graph.addEdge(2, 0, 3);
    graph.addEdge(3, 0, 0);
    graph.addEdge(0, 1, 3);
    graph.addEdge(3, 2, 0);
    const Graph<double> up = reordered(graph, EdgeOrder::Ascending, 0);
    const Graph<double> down = reordered(graph, EdgeOrder::Descending, 0);
    const Sequence<Edge<double>>& neighbors = up.neighbors(0);
    EXPECT_EQ(neighbors[0].to, 3);
    EXPECT_EQ(neighbors[1].to, 1);
    EXPECT_EQ(neighbors[2].to, 2);
    EXPECT_EQ(up.neighbors(3)[0].to, 0);
    for (int u = 0; u < graph.size(); ++u) {
        const Sequence<Edge<double>>& a = up.neighbors(u);
        const Sequence<Edge<double>>& b = down.neighbors(u);
        ASSERT_EQ(a.GetLength(), b.GetLength());
        for (int i = 0; i < a.GetLength(); ++i)
            EXPECT_EQ(a[i].to, b[b.GetLength() - 1 - i].to);
    }
    EXPECT_NO_THROW(checkSameInput(graph, up, 4));
    EXPECT_NO_THROW(checkSameInput(graph, down, 2));
}

TEST(EdgeOrder, ShufflePreservesWeightsAndIsRepeatable) {
    const Graph<double> graph = generate<double>({Topology::Random, 40, 100, 913, 0, 7});
    const Graph<double> first = reordered(graph, EdgeOrder::Shuffled, 2718);
    const Graph<double> second = reordered(graph, EdgeOrder::Shuffled, 2718);
    EXPECT_NO_THROW(checkSameInput(graph, first, 0));
    bool changed = false;
    for (int u = 0; u < first.size(); ++u) {
        const Sequence<Edge<double>>& list = first.neighbors(u);
        for (int i = 0; i < list.GetLength(); ++i) {
            EXPECT_EQ(list[i].to, second.neighbors(u)[i].to);
            if (list[i].to != graph.neighbors(u)[i].to) changed = true;
        }
    }
    EXPECT_TRUE(changed);
}

TEST(EdgeOrder, DetectsChangesEvenOffTheShortestRoute) {
    const Graph<double> original = exampleGraph();
    Graph<double> copy = original;
    copy.setWeight(0, 2, 8);
    EXPECT_THROW(checkSameInput(original, copy, 0), std::logic_error);
    copy.removeEdge(0, 2);
    EXPECT_THROW(checkSameInput(original, copy, 0), std::logic_error);
    copy.addEdge(0, 3, 7);
    EXPECT_THROW(checkSameInput(original, copy, 0), std::logic_error);
}
