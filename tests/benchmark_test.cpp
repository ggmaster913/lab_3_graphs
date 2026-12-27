#include "application.h"
#include <gtest/gtest.h>
#include <sstream>

namespace lab {

TEST(Measurement, HasInputMetadataAndDoesNotMutateGraph) {
    const Graph<double> graph = exampleGraph();
    const std::string before = describeGraph(graph);
    const Timing result = compare(graph, 2, 3);
    EXPECT_EQ(result.vertices, 4);
    EXPECT_EQ(result.edges, 3);
    EXPECT_EQ(result.source, 2);
    EXPECT_EQ(result.repeats, 3);
    EXPECT_GE(result.dijkstraUs, 0);
    EXPECT_GE(result.bellmanUs, 0);
    EXPECT_EQ(describeGraph(graph), before);
}

TEST(Measurement, EvenMedianUsesBothCentralSamples) {
    std::ostringstream samples;
    samples.precision(17);
    const Timing result = compare(exampleGraph(), 0, 2, &samples);
    std::istringstream input(samples.str());
    double d1, b1, d2, b2;
    char sep;
    ASSERT_TRUE(input >> sep >> d1 >> sep >> b1 >> sep >> d2 >> sep >> b2);
    EXPECT_DOUBLE_EQ(result.dijkstraUs, (d1 + d2) / 2);
    EXPECT_DOUBLE_EQ(result.bellmanUs, (b1 + b2) / 2);
}

TEST(Measurement, RejectInvalidRequestsAndReportWriteFailure) {
    EXPECT_THROW(compare(exampleGraph(), 0, 0), std::invalid_argument);
    EXPECT_THROW(compare(exampleGraph(), 0, 102), std::invalid_argument);
    EXPECT_THROW(compare(Graph<double>(), 0), std::out_of_range);
    EXPECT_THROW(compare(exampleGraph(), 4), std::out_of_range);
    EXPECT_THROW(exportTiming(Timing{}, "."), std::runtime_error);
}

} // namespace lab
