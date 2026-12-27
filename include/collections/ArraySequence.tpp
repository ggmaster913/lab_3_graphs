#pragma once

#include "ArraySequence.h"

template<typename T>
void ArraySequence<T>::AppendInternal(const T& item) {
    const int oldSize = items.GetSize();
    if (oldSize == std::numeric_limits<int>::max()) {
        throw std::length_error("Достигнут предел размера последовательности");
    }
    // Ссылка может указывать в старый буфер, который освободит Resize.
    T value = item;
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
