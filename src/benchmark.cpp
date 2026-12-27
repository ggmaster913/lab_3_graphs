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


// На короткой серии достаточно упорядочить копию вставками. Исходный порядок нужен для CSV.
double median(DynamicArray<double> times) {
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

double elapsed(const Graph<double>& graph, int source, Algorithm algorithm,
               const Paths<double>& expected) {
    const Clock::time_point start = Clock::now();
    const Paths<double> result = shortestPaths(graph, source, algorithm);
    const Clock::time_point stop = Clock::now();

    // Читаем весь ответ за пределами замера. Один алгоритм должен повторить свой результат.
    for (int i = 0; i < graph.size(); ++i) {
        if (result.reachable[i] != expected.reachable[i] ||
            (result.reachable[i] && (result.distance[i] != expected.distance[i] ||
                                     result.parent[i] != expected.parent[i])))
            throw std::logic_error("Повторный поиск дал другой ответ");
    }
    return std::chrono::duration<double, std::micro>(stop - start).count();
}

} // namespace

Timing compare(const Graph<double>& graph, int source, int repeats, std::ostream* samples) {
    if (repeats < 1 || repeats > 101)
        throw std::invalid_argument("Допустимо от 1 до 101 повторов");
    graph.vertex(source);
    verify(graph, source);
    const Paths<double> d = shortestPaths(graph, source, Algorithm::Dijkstra);
    const Paths<double> b = shortestPaths(graph, source, Algorithm::BellmanFord);
    DynamicArray<double> dTimes(repeats), bTimes(repeats);
    for (int i = 0; i < repeats; ++i) {
        if (i % 2 == 0) {
            dTimes[i] = elapsed(graph, source, Algorithm::Dijkstra, d);
            bTimes[i] = elapsed(graph, source, Algorithm::BellmanFord, b);
        } else {
            bTimes[i] = elapsed(graph, source, Algorithm::BellmanFord, b);
            dTimes[i] = elapsed(graph, source, Algorithm::Dijkstra, d);
        }
    }
    if (samples) {
        for (int i = 0; i < repeats; ++i)
            *samples << ',' << dTimes[i] << ',' << bTimes[i];
    }
    return {graph.size(), graph.edgeCount(), source, repeats, median(dTimes), median(bTimes)};
}

std::string describeTiming(const Timing& t) {
    std::ostringstream out;
    out << "V = " << t.vertices << ", E = " << t.edges << ", источник " << vertexName(t.source)
        << "\nПовторов — " << t.repeats << ". Медианы времени поиска\n"
        << std::fixed << std::setprecision(3)
        << "Дейкстра    " << t.dijkstraUs << " мкс\n"
        << "Беллман — Форд    " << t.bellmanUs << " мкс";
    return out.str();
}

void writeHeader(std::ostream& out) {
    out << "vertices,edges,source,repeats,dijkstra_median_us,bellman_ford_median_us";
}

void writeTiming(std::ostream& out, const Timing& t) {
    out << t.vertices << ',' << t.edges << ',' << t.source << ',' << t.repeats
        << std::fixed << std::setprecision(4) << ',' << t.dijkstraUs << ',' << t.bellmanUs;
}

void exportTiming(const Timing& timing, const std::string& path) {
    std::ofstream out(path);
    out.imbue(std::locale::classic());
    writeHeader(out);
    out << '\n';
    writeTiming(out, timing);
    out << '\n';
    out.close();
    if (!out) throw std::runtime_error("Не удалось записать CSV");
}

} // namespace lab
