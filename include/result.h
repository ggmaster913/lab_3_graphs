#pragma once

#include "trace.h"

namespace lab {

enum class Algorithm;
template<class W> class Graph;

namespace detail {

template<class W>
struct Mark {
    bool reached = false;
    W distance{};
    int parent = -1;
};

} // namespace detail

// Снимок одного поиска. Внутри только номер источника и собственный массив
// меток, поэтому чтение маршрута не зависит от времени жизни графа.
template<class W>
class Paths {
public:
    int source() const { return source_; }
    int size() const { return marks_.GetSize(); }
    bool reachable(int v) const { return marks_[v].reached; }
    W distance(int v) const;  // Ошибка, если до v нет пути.
    int parent(int v) const { return marks_[v].parent; }  // −1, если предшественника нет.
    DynamicArray<int> pathTo(int target) const;

private:
    // Присваивание идёт в порядке объявления. Если копия массива не удалась,
    // прежние метки остаются на месте, а номер источника ещё не изменён.
    DynamicArray<detail::Mark<W>> marks_;
    int source_;

    Paths(int source, int n);
    template<class T>
    friend Paths<T> shortestPaths(const Graph<T>&, int, Algorithm, Trace<T>*, int*);
};

class Components {
public:
    int count() const { return count_; }
    int size() const { return labels_.GetSize(); }
    int label(int v) const { return labels_[v]; }  // Нумерация с нуля.
    const DynamicArray<int>& labels() const { return labels_; }

private:
    // Число компонент меняется только после успешного копирования меток.
    DynamicArray<int> labels_;
    int count_ = 0;

    explicit Components(int n);
    template<class W>
    friend Components components(const Graph<W>&, Trace<W>*);
};

} // namespace lab

#include "result.tpp"
