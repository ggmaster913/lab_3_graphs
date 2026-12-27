#include "application.h"
#include "edge_order.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>

namespace {
using namespace lab;

constexpr int repeats = 15;
constexpr unsigned seed = 913;
constexpr unsigned permutationSeed = 2718;
constexpr double low = 1;
constexpr double high = 20;

Graph<double> build(Topology topology, int n, int e = -1) {
    return generate(Generation<double>{topology, n, e, seed, low, high});
}

void measure(std::ostream& out, const char* topology, const Graph<double>& graph,
             int source, const char* order = nullptr, bool shuffled = false) {
    const Timing result = compare(graph, source, repeats);
    out << std::defaultfloat << (order ? "order" : "size") << ',' << topology << ','
        << seed << ',' << low << ',' << high << ',' << (order ? order : "generated") << ',';
    if (shuffled) out << permutationSeed;
    out << ',' << LAB_BUILD_TYPE << ',';
    writeTiming(out, result);
    out << '\n';
    std::cout << topology << "   " << (order ? order : "generated") << "   "
              << describeTiming(result) << "\n\n";
}

void compareOrders(std::ostream& out, int edges) {
    const Graph<double> original = build(Topology::Random, 256, edges);
    const EdgeOrder orders[] = {EdgeOrder::Ascending, EdgeOrder::Descending, EdgeOrder::Shuffled};
    const char* names[] = {"ascending", "descending", "shuffled"};
    for (int i = 0; i < 3; ++i) {
        const Graph<double> graph = reordered(original, orders[i], permutationSeed);
        checkSameInput(original, graph, 0);
        measure(out, "random", graph, 0, names[i], orders[i] == EdgeOrder::Shuffled);
    }
}

void series(const std::string& path) {
    std::ofstream out(path);
    out.imbue(std::locale::classic());
    if (!out) throw std::runtime_error("Не удалось открыть CSV");
    out << "experiment,topology,seed,low,high,edge_order,shuffle_seed,build,";
    writeHeader(out, repeats);
    out << '\n';

    for (int n = 64; n <= 512; n *= 2) {
        const Graph<double> chain = build(Topology::Chain, n);
        measure(out, "chain", chain, 0);
        measure(out, "chain", chain, n - 1);
        measure(out, "star", build(Topology::Star, n), 0);
        measure(out, "random", build(Topology::Random, n, n / 2), 0);
        measure(out, "random", build(Topology::Random, n, 3 * n), 0);
        measure(out, "random", build(Topology::Random, n, n * (n - 1) / 8), 0);
        measure(out, "complete", build(Topology::Complete, n), 0);
    }
    compareOrders(out, 768);
    compareOrders(out, 8160);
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
