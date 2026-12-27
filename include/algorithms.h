#pragma once

#include "graph.h"
#include "result.h"

namespace lab {

enum class Algorithm { Dijkstra, BellmanFord };

// Новому запуску нужен собственный результат. Необязательный журнал
// принадлежит вызывающему коду и заполняется заново.
template<class W>
Paths<W> shortestPaths(const Graph<W>& g, int source, Algorithm algorithm,
                       Trace<W>* trace = nullptr);

// Для измерений можно отдельно получить число проходов Беллмана — Форда.
template<class W>
Paths<W> shortestPaths(const Graph<W>& g, int source, Algorithm algorithm,
                       Trace<W>* trace, int* passes);

template<class W>
Components components(const Graph<W>& g);

template<class W>
Components components(const Graph<W>& g, Trace<W>* trace);

} // namespace lab

#include "algorithms.tpp"
