#pragma once

#include "ICollection.h"

template <typename T>
class DynamicArray : public ICollection<T> {
    T* data = nullptr;
    int size = 0;
    int capacity = 0;
public:
    explicit DynamicArray(int size = 0);
    DynamicArray(const T* items, int count);
    DynamicArray(const DynamicArray<T>& other);
    DynamicArray(DynamicArray<T>&& other) noexcept;
    ~DynamicArray() override;

    const T& Get(int index) const override;
    int GetSize() const;
    int GetCapacity() const;
    void Set(int index, const T& value);

    void Reserve(int newCapacity);
    void Resize(int newSize);
    void Swap(DynamicArray<T>& other) noexcept;
    DynamicArray<T>& operator=(const DynamicArray<T>& other);
    DynamicArray<T>& operator=(DynamicArray<T>&& other) noexcept;

    T& operator[](int index);
    const T& operator[](int index) const;
    int GetCount() const override;
};

#include "DynamicArray.tpp"
