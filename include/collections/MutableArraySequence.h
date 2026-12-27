#pragma once

#include "ArraySequence.h"

template<typename T>
class MutableArraySequence : public ArraySequence<T> {
public:
    using ArraySequence<T>::ArraySequence;
    void Append(const T& item) override;
    void RemoveAt(int index);

    const T& operator[](int index) const {
        return this->Get(index);
    }

    T& operator[](int index) {
        return this->items[index];
    }
};

#include "MutableArraySequence.tpp"
