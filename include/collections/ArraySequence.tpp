#pragma once

#include "ArraySequence.h"
#include <limits>
#include <stdexcept>

template<typename T>
void ArraySequence<T>::AppendInternal(const T& item) {
    const int oldSize = items.GetSize();
    const int limit = std::numeric_limits<int>::max();
    if (oldSize == limit) {
        throw std::length_error("Достигнут предел размера последовательности");
    }
    // Аргумент может быть элементом того же буфера. Сохраняем его до роста.
    const T value = item;
    if (oldSize == items.GetCapacity()) {
        // Стратегию роста выбирает последовательность. Удваиваем без переполнения.
        int capacity = 1;
        if (oldSize > limit / 2) capacity = limit;
        else if (oldSize > 0) capacity = oldSize * 2;
        items.Reserve(capacity);
    }
    items.Resize(oldSize + 1);
    try {
        items.Set(oldSize, value);
    } catch (...) {
        items.Resize(oldSize);
        throw;
    }
}

template<typename T>
const T& ArraySequence<T>::GetFirst() const {
    return items.Get(0);
}

template<typename T>
const T& ArraySequence<T>::GetLast() const {
    return items.Get(items.GetSize() - 1);
}

template<typename T>
int ArraySequence<T>::GetLength() const {
    return items.GetSize();
}

template<typename T>
const T& ArraySequence<T>::Get(int index) const {
    return items.Get(index);
}
