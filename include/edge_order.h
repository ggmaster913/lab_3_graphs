#pragma once

#include "graph.h"

namespace lab {

enum class EdgeOrder { Ascending, Descending, Shuffled };

// Собираем тот же граф с другим порядком записей внутри списков.
Graph<double> reordered(const Graph<double>& graph, EdgeOrder order, unsigned seed);
void checkSameInput(const Graph<double>& original, const Graph<double>& candidate, int source);

} // namespace lab
