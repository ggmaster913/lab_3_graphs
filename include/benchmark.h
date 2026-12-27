#pragma once

#include "graph.h"

#include <iosfwd>
#include <string>

namespace lab {

struct Sample {
    double dijkstraUs, bellmanUs, bfsUs;
};

struct Timing {
    int vertices = 0, edges = 0, source = 0, repeats = 0;
    int reachable = 0, passes = 0, componentCount = 0;
    double dijkstraUs = 0, bellmanUs = 0, bfsUs = 0;
    DynamicArray<Sample> samples{};
};

Timing compare(const Graph<double>& graph, int source, int repeats = 9);
std::string describeTiming(const Timing& timing);
void exportTiming(const Timing& timing, const std::string& path);
void writeHeader(std::ostream& out, int repeats = 9);
void writeTiming(std::ostream& out, const Timing& timing);

} // namespace lab
