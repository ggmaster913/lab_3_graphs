#pragma once

#include "MutableArraySequence.h"

template<typename T>
void MutableArraySequence<T>::Append(const T& item) {
    this->AppendInternal(item);
}

template<typename T>
void MutableArraySequence<T>::RemoveAt(int index) {
    const int length = this->GetLength();
    if (index < 0 || index >= length) throw std::out_of_range("Индекс вне диапазона");
    for (int i = index; i < length - 1; ++i) this->items[i] = this->items[i + 1];
    this->items.Resize(length - 1);
}
