#include "benchmark.h"
#include "names.h"
#include "verification.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace lab {
namespace {

using Clock = std::chrono::steady_clock;

// Короткие серии упорядочиваем вставками. Исходные времена остаются в порядке запусков.
double median(DynamicArray<double>& times) {
    for (int i = 1; i < times.GetSize(); ++i) {
        const double current = times[i];
        int j = i;
        while (j > 0 && times[j - 1] > current) {
            times[j] = times[j - 1];
            --j;
        }
        times[j] = current;
    }
    const int n = times.GetSize();
    return (times[(n - 1) / 2] + times[n / 2]) / 2;
}

double timeSearch(const Graph<double>& graph, int source, Algorithm algorithm,
                  const Paths<double>& expected) {
    const Clock::time_point start = Clock::now();
    const Paths<double> result = shortestPaths(graph, source, algorithm);
    const Clock::time_point stop = Clock::now();

    // На неизменном входе сверяем каждый метод с его собственным прогревом.
    for (int i = 0; i < graph.size(); ++i) {
        if (result.reachable(i) != expected.reachable(i) ||
            (result.reachable(i) && (result.distance(i) != expected.distance(i) ||
                                     result.parent(i) != expected.parent(i))))
            throw std::logic_error("Повторный поиск дал другой ответ");
    }
    return std::chrono::duration<double, std::micro>(stop - start).count();
}

double timeComponents(const Graph<double>& graph, const Components& expected) {
    const Clock::time_point start = Clock::now();
    const Components result = components(graph);
    const Clock::time_point stop = Clock::now();

    for (int v = 0; v < graph.size(); ++v) {
        if (result.label(v) != expected.label(v))
            throw std::logic_error("Повторный обход дал другое разбиение");
    }
    return std::chrono::duration<double, std::micro>(stop - start).count();
}

void summarize(Timing& timing) {
    const int n = timing.repeats;
    DynamicArray<double> dijkstra(n), bellman(n), bfs(n);
    for (int i = 0; i < n; ++i) {
        dijkstra[i] = timing.samples[i].dijkstraUs;
        bellman[i] = timing.samples[i].bellmanUs;
        bfs[i] = timing.samples[i].bfsUs;
    }
    timing.dijkstraUs = median(dijkstra);
    timing.bellmanUs = median(bellman);
    timing.bfsUs = median(bfs);
}

} // namespace

Timing compare(const Graph<double>& graph, int source, int repeats) {
    if (repeats < 1 || repeats > 101)
        throw std::invalid_argument("Допустимо от 1 до 101 повторов");
    graph.checkVertex(source);
    verify(graph, source);

    Timing timing;
    timing.vertices = graph.size();
    timing.edges = graph.edgeCount();
    timing.source = source;
    timing.repeats = repeats;
    timing.samples.Resize(repeats);

    // Объём выполненного поиска считаем при прогреве, вне таймера.
    const Paths<double> d = shortestPaths(graph, source, Algorithm::Dijkstra);
    const Paths<double> b = shortestPaths<double>(graph, source, Algorithm::BellmanFord,
                                                  nullptr, &timing.passes);
    for (int v = 0; v < graph.size(); ++v)
        if (d.reachable(v)) ++timing.reachable;

    for (int i = 0; i < repeats; ++i) {
        Sample& row = timing.samples[i];
        if (i % 2 == 0) {
            row.dijkstraUs = timeSearch(graph, source, Algorithm::Dijkstra, d);
            row.bellmanUs = timeSearch(graph, source, Algorithm::BellmanFord, b);
        } else {
            row.bellmanUs = timeSearch(graph, source, Algorithm::BellmanFord, b);
            row.dijkstraUs = timeSearch(graph, source, Algorithm::Dijkstra, d);
        }
    }

    // BFS решает другую задачу. Измеряем всё разбиение отдельной серией.
    const Components groups = components(graph);
    timing.componentCount = groups.count();
    for (int i = 0; i < repeats; ++i)
        timing.samples[i].bfsUs = timeComponents(graph, groups);
    summarize(timing);
    return timing;
}

std::string describeTiming(const Timing& t) {
    std::ostringstream out;
    out << "V = " << t.vertices << ", E = " << t.edges << ", источник " << vertexName(t.source)
        << ", достижимо " << t.reachable << " из " << t.vertices
        << "\nПовторов — " << t.repeats << ". Медианы времени поиска\n"
        << std::fixed << std::setprecision(3)
        << "Дейкстра    " << t.dijkstraUs << " мкс\n"
        << "Беллман — Форд    " << t.bellmanUs << " мкс, проходов " << t.passes
        << "\n\nОтдельный замер компонент связности\n"
        << "BFS    " << t.bfsUs << " мкс, компонент " << t.componentCount;
    return out.str();
}

void writeHeader(std::ostream& out, int repeats) {
    out << "vertices,edges,source,repeats,reachable,bellman_passes,components,"
           "dijkstra_median_us,bellman_ford_median_us,bfs_median_us";
    for (int i = 1; i <= repeats; ++i)
        out << ",dijkstra_" << i << "_us,bellman_ford_" << i << "_us,bfs_" << i << "_us";
}

void writeTiming(std::ostream& out, const Timing& t) {
    out << t.vertices << ',' << t.edges << ',' << t.source << ',' << t.repeats << ','
        << t.reachable << ',' << t.passes << ',' << t.componentCount << ','
        << std::fixed << std::setprecision(4) << t.dijkstraUs << ',' << t.bellmanUs << ',' << t.bfsUs;
    for (int i = 0; i < t.repeats; ++i) {
        const Sample& row = t.samples[i];
        out << ',' << row.dijkstraUs << ',' << row.bellmanUs << ',' << row.bfsUs;
    }
}

void exportTiming(const Timing& timing, const std::string& path) {
    std::ofstream out(path);
    out.imbue(std::locale::classic());
    writeHeader(out, timing.repeats);
    out << '\n';
    writeTiming(out, timing);
    out << '\n';
    out.close();
    if (!out) throw std::runtime_error("Не удалось записать CSV");
}

} // namespace lab
