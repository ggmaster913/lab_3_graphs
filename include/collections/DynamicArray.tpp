#pragma once

#include "DynamicArray.h"
#include <stdexcept>

template <typename T>
DynamicArray<T>::DynamicArray(int size) : size(size), capacity(size) {
    if (size < 0) throw std::invalid_argument("Размер массива не может быть отрицательным");
    if (size > 0) data = new T[size]();
}

// Делегирование даёт готового владельца памяти до первого присваивания.
// Если копирование элемента бросит исключение, деструктор освободит весь буфер.
template <typename T>
DynamicArray<T>::DynamicArray(const T* items, int count) : DynamicArray(count) {
    if (count > 0 && items == nullptr) {
        throw std::invalid_argument("Нет данных для копирования элементов массива");
    }
    for (int i = 0; i < count; i++) data[i] = items[i];
}

template <typename T>
DynamicArray<T>::DynamicArray(const DynamicArray<T>& other)
    : DynamicArray(other.data, other.size) {}

template <typename T>
DynamicArray<T>::DynamicArray(DynamicArray<T>&& other) noexcept {
    Swap(other);
}

template <typename T>
DynamicArray<T>::~DynamicArray() {
    delete[] data;
}

template <typename T>
const T& DynamicArray<T>::Get(int index) const {
    if (index < 0 || index >= size) throw std::out_of_range("Индекс вне диапазона");
    return data[index];
}

template <typename T>
int DynamicArray<T>::GetSize() const {
    return size;
}

template <typename T>
int DynamicArray<T>::GetCapacity() const {
    return capacity;
}

template <typename T>
void DynamicArray<T>::Set(int index, const T& value) {
    (*this)[index] = value;
}

template <typename T>
void DynamicArray<T>::Reserve(int newCapacity) {
    if (newCapacity < 0) throw std::invalid_argument("Ёмкость массива не может быть отрицательной");
    if (newCapacity <= capacity) return;

    // Логическая длина не меняется. Старый буфер остаётся у массива до конца копирования.
    DynamicArray<T> next(newCapacity);
    for (int i = 0; i < size; i++) next.data[i] = data[i];
    next.size = size;
    Swap(next);
}

template <typename T>
void DynamicArray<T>::Resize(int newSize) {
    if (newSize < 0) throw std::invalid_argument("Размер массива не может быть отрицательным");
    if (newSize > capacity) {
        Reserve(newSize);  // Новые ячейки уже инициализированы при выделении.
    } else {
        for (int i = size; i < newSize; i++) data[i] = T();
    }
    size = newSize;
}

template <typename T>
void DynamicArray<T>::Swap(DynamicArray<T>& other) noexcept {
    T* oldData = data;
    int oldSize = size;
    int oldCapacity = capacity;
    data = other.data;
    size = other.size;
    capacity = other.capacity;
    other.data = oldData;
    other.size = oldSize;
    other.capacity = oldCapacity;
}

template <typename T>
DynamicArray<T>& DynamicArray<T>::operator=(const DynamicArray<T>& other) {
    // Копирование может бросить исключение, в том числе внутри последовательности.
    if (this != &other) {
        DynamicArray<T> copy(other);
        Swap(copy);
    }
    return *this;
}

template <typename T>
DynamicArray<T>& DynamicArray<T>::operator=(DynamicArray<T>&& other) noexcept {
    if (this == &other) return *this;
    DynamicArray<T> previous;
    previous.Swap(*this);
    Swap(other);
    return *this;
}

template <typename T>
T& DynamicArray<T>::operator[](int index) {
    if (index < 0 || index >= size) throw std::out_of_range("Индекс вне диапазона");
    return data[index];
}

template <typename T>
const T& DynamicArray<T>::operator[](int index) const {
    return Get(index);
}

template <typename T>
int DynamicArray<T>::GetCount() const {
    return GetSize();
}
