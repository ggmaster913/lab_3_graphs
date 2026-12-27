#pragma once

#include "collections/DynamicArray.h"

#include <stdexcept>

namespace lab {

// Снимок одного запуска. В нём нет ссылок на граф и на временные данные поиска.
template<class W>
struct Paths {
    int source;
    DynamicArray<bool> reachable;
    DynamicArray<W> distance;  // Читать только для достигнутых вершин.
    DynamicArray<int> parent;

    DynamicArray<int> pathTo(int target) const {
        const int n = reachable.GetSize();
        if (target < 0 || target >= n)
            throw std::out_of_range("Нет такой целевой вершины");
        if (!reachable[target])
            return DynamicArray<int>(0);

        // Сначала проверяем цепочку. Даже при цикле проверка займёт не более V шагов.
        int length = 1;
        int v = target;
        while (v != source) {
            v = parent[v];
            if (v < 0 || v >= n || !reachable[v] || length == n)
                throw std::logic_error("Повреждена цепочка предшественников");
            ++length;
        }

        // Идём от цели к источнику, заполняя маршрут с конца.
        DynamicArray<int> route(length);
        v = target;
        for (int i = length - 1; i >= 0; --i) {
            route[i] = v;
            if (i > 0)
                v = parent[v];
        }
        return route;
    }
};

struct Components {
    int count;
    DynamicArray<int> label;  // Номера компонент от 0 до count − 1.
};

}  // namespace lab
