#pragma once

#include <stdexcept>

namespace lab {

template<class W>
Paths<W>::Paths(int source, int n) : source_(source), marks_(n) {
    marks_[source].reached = true;
}

template<class W>
W Paths<W>::distance(int v) const {
    if (!reachable(v))
        throw std::logic_error("До вершины нет пути");
    return marks_[v].distance;
}

namespace detail {

// Получаем размер будущего массива и заодно проверяем цепочку.
// Даже при цикле проверка займёт не более V шагов.
template<class W>
int routeSize(const DynamicArray<Mark<W>>& marks, int source, int target) {
    if (!marks[target].reached)
        return 0;
    int length = 1;
    int v = target;
    while (v != source) {
        v = marks[v].parent;
        if (v < 0 || v >= marks.GetSize() || !marks[v].reached || length == marks.GetSize())
            throw std::logic_error("Повреждена цепочка предшественников");
        ++length;
    }
    return length;
}

} // namespace detail

template<class W>
DynamicArray<int> Paths<W>::pathTo(int target) const {
    const int length = detail::routeSize(marks_, source_, target);
    // Заполняем путь с конца. Оба прохода занимают время порядка длины пути.
    DynamicArray<int> route(length);
    int v = target;
    for (int i = length - 1; i >= 0; --i) {
        route[i] = v;
        if (i > 0)
            v = parent(v);
    }
    return route;
}

inline Components::Components(int n) : labels_(n) {
    for (int v = 0; v < n; ++v)
        labels_[v] = -1;
}

} // namespace lab
