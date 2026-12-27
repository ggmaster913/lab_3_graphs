#pragma once

#include "Sequence.h"

template<typename T>
int Sequence<T>::GetCount() const {
    return this->GetLength();
}

template<typename T>
const T& Sequence<T>::operator[](int index) const {
    return this->Get(index);
}
