#pragma once

#include "ICollection.h"

template<typename T>
class Sequence : public ICollection<T> {
public:
    virtual const T& GetFirst() const = 0;
    virtual const T& GetLast() const = 0;
    const T& Get(int index) const override = 0;
    virtual int GetLength() const = 0;
    int GetCount() const override;

    virtual void Append(const T& item) = 0;
    const T& operator[](int index) const;
};

#include "Sequence.tpp"
