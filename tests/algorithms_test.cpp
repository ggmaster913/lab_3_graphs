#include "algorithms.h"
#include "generator.h"

#include <gtest/gtest.h>
#include <limits>

using namespace lab;

static Graph<int> campus() {
    Graph<int> graph(4);
    graph.addEdge(0, 1, 2);
    graph.addEdge(1, 2, 1);
    graph.addEdge(0, 2, 7);
    return graph;
}

static void checkCampus(Algorithm method) {
    const Graph<int> g = campus();
    const Paths<int> paths = shortestPaths(g, 0, method);
    EXPECT_EQ(paths.distance(0), 0);
    EXPECT_EQ(paths.distance(1), 2);
    EXPECT_EQ(paths.distance(2), 3);
    EXPECT_EQ(g.weight(0, 2), 7);

    const DynamicArray<int> path = paths.pathTo(2);
    ASSERT_EQ(path.GetSize(), 3);
    EXPECT_EQ(path[0], 0);
    EXPECT_EQ(path[1], 1);
    EXPECT_EQ(path[2], 2);

    EXPECT_FALSE(paths.reachable(3));
    EXPECT_EQ(paths.parent(3), -1);
    EXPECT_EQ(paths.pathTo(3).GetSize(), 0);
    EXPECT_THROW(paths.distance(3), std::logic_error);
}

TEST(Dijkstra, Campus) {
    checkCampus(Algorithm::Dijkstra);
}

TEST(BellmanFord, Campus) {
    checkCampus(Algorithm::BellmanFord);
}

static void checkEdits(Algorithm method) {
    Graph<int> g = campus();
    const Paths<int> before = shortestPaths(g, 0, method);
    g.addEdge(2, 3, 0);
    const Paths<int> after = shortestPaths(g, 0, method);
    EXPECT_EQ(after.distance(3), 3);
    EXPECT_EQ(after.pathTo(3).GetSize(), 4);
    EXPECT_FALSE(before.reachable(3));

    EXPECT_THROW(g.setWeight(2, 3, -1), std::invalid_argument);
    EXPECT_EQ(g.weight(3, 2), 0);
    EXPECT_EQ(shortestPaths(g, 0, method).distance(3), 3);

    const Paths<int> back = shortestPaths(g, 3, method);
    EXPECT_EQ(back.distance(0), 3);
    g.removeEdge(2, 3);
    EXPECT_FALSE(shortestPaths(g, 3, method).reachable(0));
    EXPECT_EQ(back.pathTo(0).GetSize(), 4);
}

TEST(Dijkstra, ZeroEdgeAndRepeatedQueries) {
    checkEdits(Algorithm::Dijkstra);
}

TEST(BellmanFord, ZeroEdgeAndRepeatedQueries) {
    checkEdits(Algorithm::BellmanFord);
}

static void checkReverseChain(Algorithm method) {
    const Graph<int> chain = generate<int>({Topology::Chain, 9, -1, 5, 2, 2});
    const Paths<int> back = shortestPaths(chain, 8, method);
    const DynamicArray<int> route = back.pathTo(0);
    ASSERT_EQ(route.GetSize(), 9);
    for (int i = 0; i < chain.size(); ++i) {
        EXPECT_EQ(route[i], 8 - i);
        EXPECT_EQ(back.distance(8 - i), i * 2);
    }
}

TEST(Dijkstra, ReverseChain) {
    checkReverseChain(Algorithm::Dijkstra);
}

TEST(BellmanFord, ReverseChain) {
    checkReverseChain(Algorithm::BellmanFord);
}

static void checkSingleton(Algorithm method) {
    const Graph<int> one(1);
    const Paths<int> paths = shortestPaths(one, 0, method);
    const DynamicArray<int> route = paths.pathTo(0);
    ASSERT_EQ(route.GetSize(), 1);
    EXPECT_EQ(route[0], 0);
    EXPECT_TRUE(paths.reachable(0));
    EXPECT_EQ(paths.distance(0), 0);
    EXPECT_EQ(paths.parent(0), -1);

    EXPECT_THROW(paths.pathTo(-1), std::out_of_range);
    EXPECT_THROW(paths.pathTo(1), std::out_of_range);
    EXPECT_THROW(paths.distance(1), std::out_of_range);
    EXPECT_THROW(paths.parent(-1), std::out_of_range);
    EXPECT_THROW(shortestPaths(Graph<int>(), 0, method), std::out_of_range);
    EXPECT_THROW(shortestPaths(one, -1, method), std::out_of_range);
    EXPECT_THROW(shortestPaths(one, 1, method), std::out_of_range);
}

TEST(Dijkstra, SingletonAndInvalidVertices) {
    checkSingleton(Algorithm::Dijkstra);
}

TEST(BellmanFord, SingletonAndInvalidVertices) {
    checkSingleton(Algorithm::BellmanFord);
}

static void checkZeroCycle(Algorithm method) {
    Graph<double> g(4);
    g.addEdge(3, 2, 0.125);
    g.addEdge(2, 1, 0.0);
    g.addEdge(1, 0, 0.0);
    g.addEdge(0, 2, 0.0);
    const Paths<double> result = shortestPaths(g, 3, method);
    for (int v = 0; v < 3; ++v) {
        EXPECT_TRUE(result.reachable(v));
        EXPECT_DOUBLE_EQ(result.distance(v), 0.125);
        EXPECT_LE(result.pathTo(v).GetSize(), 3);
    }
}

TEST(Dijkstra, ZeroCycleHasNoParentCycle) {
    checkZeroCycle(Algorithm::Dijkstra);
}

TEST(BellmanFord, ZeroCycleHasNoParentCycle) {
    checkZeroCycle(Algorithm::BellmanFord);
}

static void checkMaximum(Algorithm method) {
    constexpr int limit = std::numeric_limits<int>::max();
    Graph<int> g(4);
    g.addEdge(0, 1, limit);
    g.addEdge(1, 2, 0);
    const Paths<int> paths = shortestPaths(g, 0, method);
    EXPECT_EQ(paths.distance(2), limit);
    EXPECT_TRUE(paths.reachable(2));
    EXPECT_FALSE(paths.reachable(3));
    g.setWeight(1, 2, 1);
    EXPECT_THROW(shortestPaths(g, 0, method), std::overflow_error);

    // Через 1 сумма слишком велика, через 3 кратчайший путь представим.
    g.addEdge(0, 3, limit);
    g.addEdge(3, 2, 0);
    const Paths<int> alternate = shortestPaths(g, 0, method);
    EXPECT_TRUE(alternate.reachable(2));
    EXPECT_EQ(alternate.distance(2), limit);
    EXPECT_EQ(alternate.parent(2), 3);
}

TEST(Dijkstra, MaximumIsAValidDistance) {
    checkMaximum(Algorithm::Dijkstra);
}

TEST(BellmanFord, MaximumIsAValidDistance) {
    checkMaximum(Algorithm::BellmanFord);
}

static void checkRealOverflow(Algorithm method) {
    Graph<double> g(3);
    g.addEdge(0, 1, std::numeric_limits<double>::max());
    g.addEdge(1, 2, 1.0);
    EXPECT_THROW(shortestPaths(g, 0, method), std::overflow_error);
    EXPECT_THROW(shortestPaths(g, 2, method), std::overflow_error);

    g.addEdge(0, 2, 0.5);
    EXPECT_DOUBLE_EQ(shortestPaths(g, 0, method).distance(1), 1.5);
}

TEST(Dijkstra, RealOverflowIsNotUnreachability) {
    checkRealOverflow(Algorithm::Dijkstra);
}

TEST(BellmanFord, RealOverflowIsNotUnreachability) {
    checkRealOverflow(Algorithm::BellmanFord);
}

TEST(Paths, CopyAssignmentAndSelfAssignment) {
    Paths<int> answer = shortestPaths(Graph<int>(1), 0, Algorithm::Dijkstra);
    const Paths<int> other = shortestPaths(campus(), 2, Algorithm::BellmanFord);
    answer = other;
    ASSERT_EQ(answer.size(), 4);
    EXPECT_EQ(answer.source(), 2);
    EXPECT_EQ(answer.distance(0), 3);
    EXPECT_FALSE(answer.reachable(3));

    const Paths<int>& same = answer;
    answer = same;
    const DynamicArray<int> route = answer.pathTo(0);
    ASSERT_EQ(route.GetSize(), 3);
    EXPECT_EQ(route[0], 2);
    EXPECT_EQ(route[1], 1);
    EXPECT_EQ(route[2], 0);
}

TEST(Components, CopyAssignmentAndSelfAssignment) {
    Components answer = components(Graph<int>(1));
    const Components other = components(campus());
    answer = other;
    ASSERT_EQ(answer.size(), 4);
    EXPECT_EQ(answer.count(), 2);
    EXPECT_NE(answer.label(0), answer.label(3));

    const Components& same = answer;
    answer = same;
    ASSERT_EQ(answer.size(), 4);
    EXPECT_EQ(answer.count(), 2);
    for (int v = 0; v < answer.size(); ++v)
        EXPECT_EQ(answer.label(v), other.label(v));
}

TEST(Paths, SnapshotSurvivesGraphAndServesSeveralTargets) {
    // Временный граф уничтожается в конце первой строки.
    Paths<int> first = shortestPaths(campus(), 0, Algorithm::Dijkstra);
    const Paths<int> saved = first;
    first = shortestPaths(campus(), 3, Algorithm::BellmanFord);

    EXPECT_EQ(saved.source(), 0);
    EXPECT_EQ(saved.size(), 4);
    EXPECT_EQ(saved.distance(2), 3);
    EXPECT_EQ(saved.pathTo(0).GetSize(), 1);
    EXPECT_EQ(saved.pathTo(1).GetSize(), 2);
    EXPECT_EQ(saved.pathTo(2).GetSize(), 3);
    EXPECT_FALSE(first.reachable(2));
}

TEST(Paths, RejectsBrokenParentChain) {
    DynamicArray<detail::Mark<int>> marks(3);
    marks[0] = {true, 0, -1};
    marks[1] = {true, 1, 2};
    marks[2] = {true, 1, 1};
    EXPECT_THROW(detail::routeSize(marks, 0, 2), std::logic_error);
    marks[1].parent = -1;
    EXPECT_THROW(detail::routeSize(marks, 0, 2), std::logic_error);
}

TEST(Paths, RejectsUnknownMethod) {
    EXPECT_THROW(shortestPaths(campus(), 0, static_cast<Algorithm>(42)), std::invalid_argument);
}

static void checkTrace(Algorithm method) {
    Trace<int> trace;
    const Paths<int> shown = shortestPaths(campus(), 0, method, &trace);
    const Paths<int> plain = shortestPaths(campus(), 0, method);
    for (int v = 0; v < plain.size(); ++v) {
        EXPECT_EQ(shown.reachable(v), plain.reachable(v));
        EXPECT_EQ(shown.parent(v), plain.parent(v));
        if (plain.reachable(v))
            EXPECT_EQ(shown.distance(v), plain.distance(v));
    }

    ASSERT_EQ(trace.GetFirst().kind, StepKind::Source);
    int direct = -1;
    int better = -1;
    for (int i = 0; i < trace.GetLength(); ++i) {
        if (trace[i].kind == StepKind::Discover && trace[i].to == 2)
            direct = i;
        if (trace[i].kind == StepKind::Improve && trace[i].to == 2)
            better = i;
    }
    ASSERT_GE(direct, 0);
    ASSERT_GT(better, direct);
    EXPECT_EQ(trace[direct].vertex, 0);
    EXPECT_EQ(trace[direct].value, 7);
    EXPECT_EQ(trace[better].vertex, 1);
    EXPECT_EQ(trace[better].base, 2);
    EXPECT_EQ(trace[better].weight, 1);
    EXPECT_EQ(trace[better].previous, 7);
    EXPECT_EQ(trace[better].value, 3);
}

TEST(Dijkstra, TracePreservesAnswerAndShowsImprovement) {
    checkTrace(Algorithm::Dijkstra);
}

TEST(BellmanFord, TracePreservesAnswerAndShowsImprovement) {
    checkTrace(Algorithm::BellmanFord);
}

TEST(BellmanFord, CountsPassesAndStopsWhenStable) {
    const Graph<int> chain = generate<int>({Topology::Chain, 9, -1, 5, 2, 2});
    Trace<int> trace;
    int passes = 0;
    shortestPaths(chain, 0, Algorithm::BellmanFord, &trace, &passes);
    EXPECT_EQ(passes, 2);
    int recorded = 0;
    for (int i = 0; i < trace.GetLength(); ++i) {
        if (trace[i].kind == StepKind::Pass) {
            ++recorded;
            EXPECT_EQ(trace[i].vertex, recorded);
        }
    }
    EXPECT_EQ(recorded, passes);
    EXPECT_EQ(trace.GetLast().kind, StepKind::Stable);

    shortestPaths<int>(chain, 8, Algorithm::BellmanFord, nullptr, &passes);
    EXPECT_EQ(passes, 8);
    shortestPaths(Graph<int>(1), 0, Algorithm::BellmanFord, &trace, &passes);
    EXPECT_EQ(passes, 0);
    EXPECT_EQ(trace.GetLength(), 1);
}

TEST(Components, CampusAndIsolatedVertices) {
    Graph<int> g = campus();
    const Components before = components(g);
    EXPECT_EQ(before.count(), 2);
    EXPECT_EQ(before.label(0), before.label(1));
    EXPECT_EQ(before.label(0), before.label(2));
    EXPECT_NE(before.label(0), before.label(3));

    g.addEdge(2, 3, 0);
    EXPECT_EQ(components(g).count(), 1);
    g.removeEdge(3, 2);
    EXPECT_EQ(components(g).count(), 2);
    EXPECT_EQ(components(Graph<int>(0)).count(), 0);
    EXPECT_EQ(components(Graph<int>(1)).count(), 1);
    EXPECT_EQ(components(Graph<int>(9)).count(), 9);
}

TEST(Components, TraceShowsQueueAndPreservesLabels) {
    Trace<int> trace;
    const Components shown = components(campus(), &trace);
    const Components plain = components(campus());
    ASSERT_EQ(trace.GetLength(), 10);
    EXPECT_EQ(trace[0].kind, StepKind::Component);
    EXPECT_EQ(trace[7].kind, StepKind::Component);
    EXPECT_EQ(trace[7].vertex, 3);
    EXPECT_EQ(trace[7].to, 2);
    int entered = 0;
    int removed = 0;
    for (int i = 0; i < trace.GetLength(); ++i) {
        if (trace[i].kind == StepKind::Enqueue) {
            EXPECT_EQ(trace[i].vertex, entered);
            ++entered;
        }
        if (trace[i].kind == StepKind::Dequeue) {
            EXPECT_LT(removed, entered);
            EXPECT_EQ(trace[i].vertex, removed);
            ++removed;
        }
    }
    EXPECT_EQ(entered, 4);
    EXPECT_EQ(removed, 4);
    for (int i = 0; i < plain.size(); ++i)
        EXPECT_EQ(shown.label(i), plain.label(i));

    components(Graph<int>(0), &trace);
    EXPECT_EQ(trace.GetLength(), 0);
}

TEST(Components, EntireChainAndWideFrontier) {
    const Graph<int> chain = generate<int>({Topology::Chain, maxVertices, -1, 0, 0, 0});
    const Graph<int> star = generate<int>({Topology::Star, maxVertices, -1, 0, 0, 0});
    EXPECT_EQ(components(chain).count(), 1);
    EXPECT_EQ(components(star).count(), 1);
}
