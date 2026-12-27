#pragma once

#include "names.h"
#include "generator.h"
#include "verification.h"
#include "benchmark.h"

namespace lab {

Graph<double> exampleGraph();
std::string describeGraph(const Graph<double>& graph);
std::string describeTrace(const Trace<double>& trace);
std::string describePaths(const Paths<double>& paths, int target);
std::string describeComponents(const Components& parts);
std::string checkGraph(const Graph<double>& graph, int source);

} // namespace lab
