#pragma once

#include "graph.h"
#include <cstdint>
#include <limits>

namespace lab {

enum class Topology { Chain, Star, Complete, Random };

template<class W>
struct Generation {
    Topology topology;
    int vertices;
    int edges;
    unsigned seed;
    W low;
    W high;
};

namespace detail {

// Один поток для выбора пар, другой для весов. Смена диапазона весов
// не меняет набор рёбер при том же seed.
class RandomStream {
    std::uint64_t state;

public:
    explicit RandomStream(std::uint64_t seed) : state(seed) {}

    std::uint64_t next() {
        // Линейный конгруэнтный генератор с полным периодом 2^64.
        // Переполнение беззнакового числа задаёт остаток по этому модулю.
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return state;
    }

    int below(int bound) {
        // Старшие 32 бита масштабируем в [0, bound) без повторных попыток.
        return static_cast<int>(((next() >> 32) * bound) >> 32);
    }

    template<class W>
    W weight(W low, W high) {
        if (low == high) return low;
        if constexpr (std::numeric_limits<W>::is_integer) {
            const std::uint64_t width = static_cast<std::uint64_t>(high - low) + 1;
            const std::uint64_t random = next();
            // При полном диапазоне uint64_t длина интервала равна 2^64.
            if (width == 0) return static_cast<W>(random);
            // Примешиваем старшие биты, чтобы малые интервалы не зависели
            // только от младших разрядов линейного генератора.
            const std::uint64_t mixed = random ^ (random >> 32);
            return low + static_cast<W>(mixed % width);
        } else {
            // Берём 53 старших разряда и делим на 2^53.
            const W fraction = static_cast<W>((next() >> 11) / 9007199254740992.0);
            const W value = low + (high - low) * fraction;
            return value > high ? high : value;
        }
    }
};

template<class W>
void checkGeneration(const Generation<W>& spec) {
    const int n = checkedSize(spec.vertices);
    checkWeight(spec.low);
    checkWeight(spec.high);
    if (spec.low > spec.high) throw std::invalid_argument("Нижняя граница веса больше верхней");
    switch (spec.topology) {
        case Topology::Random:
            if (spec.edges < 0 || spec.edges > n * (n - 1) / 2) {
                throw std::invalid_argument("Число рёбер должно быть от 0 до V(V−1)/2");
            }
            break;
        case Topology::Chain:
        case Topology::Star:
        case Topology::Complete:
            if (spec.edges != -1) {
                throw std::invalid_argument("Число рёбер задаётся только для случайного графа");
            }
            break;
        default:
            throw std::invalid_argument("Неизвестная топология графа");
    }
}

} // namespace detail

template<class W>
Graph<W> generate(const Generation<W>& spec) {
    detail::checkGeneration(spec);
    const int n = spec.vertices;
    Graph<W> graph(n);
    detail::RandomStream pairs(spec.seed);
    detail::RandomStream weights(spec.seed + 0x9E3779B97F4A7C15ULL);

    if (spec.topology == Topology::Chain || spec.topology == Topology::Star) {
        for (int v = 1; v < n; ++v) {
            const int u = spec.topology == Topology::Chain ? v - 1 : 0;
            graph.appendPair(u, v, weights.weight(spec.low, spec.high));
        }
        return graph;
    }

    int remaining = n * (n - 1) / 2;
    int needed = spec.topology == Topology::Complete ? remaining : spec.edges;
    // Инвариант 0 <= needed <= remaining. Когда числа равны,
    // нельзя пропустить ни одной пары. Дублей нет благодаря u < v.
    for (int u = 0; u < n && needed > 0; ++u) {
        for (int v = u + 1; v < n && needed > 0; ++v) {
            if (needed == remaining || pairs.below(remaining) < needed) {
                graph.appendPair(u, v, weights.weight(spec.low, spec.high));
                --needed;
            }
            --remaining;
        }
    }
    return graph;
}

} // namespace lab
