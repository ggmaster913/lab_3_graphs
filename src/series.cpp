#include "application.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>

namespace {
using namespace lab;

constexpr int repeats = 15;
constexpr unsigned seed = 913;
constexpr double low = 1;
constexpr double high = 20;

void measure(std::ostream& out, const char* topology, const Graph<double>& graph, int source) {
    std::ostringstream raw;
    raw.imbue(std::locale::classic());
    raw << std::fixed << std::setprecision(3);
    const Timing result = compare(graph, source, repeats, &raw);
    out << std::defaultfloat << topology << ',' << seed << ',' << low << ',' << high << ',';
    writeTiming(out, result);
    out << raw.str() << '\n';
    std::cout << std::defaultfloat << topology << "   " << describeTiming(result) << "\n\n";
}

Graph<double> build(Topology topology, int n, int e = -1) {
    return generate(Generation<double>{topology, n, e, seed, low, high});
}

void series(const std::string& path) {
    std::ofstream out(path);
    out.imbue(std::locale::classic());
    if (!out) throw std::runtime_error("Не удалось открыть CSV");
    out << "topology,seed,low,high,";
    writeHeader(out);
    for (int i = 1; i <= repeats; ++i)
        out << ",dijkstra_" << i << "_us,bellman_ford_" << i << "_us";
    out << '\n';

    for (int n = 64; n <= 512; n *= 2) {
        const Graph<double> chain = build(Topology::Chain, n);
        measure(out, "chain", chain, 0);
        measure(out, "chain", chain, n - 1);
        measure(out, "star", build(Topology::Star, n), 0);
        measure(out, "random", build(Topology::Random, n, 3 * n), 0);
        measure(out, "random", build(Topology::Random, n, n * (n - 1) / 8), 0);
        measure(out, "complete", build(Topology::Complete, n), 0);
    }
    out.close();
    if (!out) throw std::runtime_error("Ошибка записи серии измерений");
}
} // namespace

int main(int argc, char** argv) {
    if (argc > 2) {
        std::cerr << "Вызов: lab3_bench [файл.csv]\n";
        return 2;
    }
    try {
        series(argc == 2 ? argv[1] : "series.csv");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
