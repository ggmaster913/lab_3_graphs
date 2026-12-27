#pragma once

#include "Sequence.h"
#include "DynamicArray.h"

template<typename T>
class ArraySequence : public Sequence<T> {
protected:
    DynamicArray<T> items;
    void AppendInternal(const T& item);
public:
    ArraySequence() = default;
    ArraySequence(const T* data, int count) : items(data, count) {}
    explicit ArraySequence(const DynamicArray<T>& array) : items(array) {}

    const T& GetFirst() const override;
    const T& GetLast() const override;
    int GetLength() const override;
    const T& Get(int index) const override;
};

#include "ArraySequence.tpp"
