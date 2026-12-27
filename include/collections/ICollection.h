#pragma once

// Общая часть интерфейсов массива и последовательности из ЛР 2.
template<typename T>
class ICollection {
public:
    virtual ~ICollection() = default;
    virtual const T& Get(int index) const = 0;
    virtual int GetCount() const = 0;
};
