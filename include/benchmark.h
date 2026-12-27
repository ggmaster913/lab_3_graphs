#pragma once

#include "graph.h"

#include <iosfwd>
#include <string>

namespace lab {

struct Timing {
    int vertices, edges, source, repeats;
    double dijkstraUs, bellmanUs;
};

// При указании потока сохраняет также времена каждой пары запусков.
Timing compare(const Graph<double>& graph, int source, int repeats = 9,
               std::ostream* samples = nullptr);
std::string describeTiming(const Timing& timing);
void exportTiming(const Timing& timing, const std::string& path);
void writeHeader(std::ostream& out);
void writeTiming(std::ostream& out, const Timing& timing);

} // namespace lab
