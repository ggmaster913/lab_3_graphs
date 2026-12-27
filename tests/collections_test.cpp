#include "collections/MutableArraySequence.h"
#include <gtest/gtest.h>
#include <utility>

TEST(DynamicArray, ValueInitializationAndBounds) {
    EXPECT_THROW(DynamicArray<int>(-1), std::invalid_argument);
    EXPECT_THROW(DynamicArray<int>(nullptr, 2), std::invalid_argument);
    DynamicArray<int> a(2);
    EXPECT_EQ(a.GetCount(), 2);
    EXPECT_EQ(a[0], 0);
    EXPECT_EQ(a.Get(1), 0);
    EXPECT_THROW(a.Get(-1), std::out_of_range);
    EXPECT_THROW(a.Set(2, 0), std::out_of_range);
    EXPECT_THROW(a.Resize(-1), std::invalid_argument);
    EXPECT_EQ(a.GetSize(), 2);
}

TEST(DynamicArray, ReserveChangesCapacityOnly) {
    DynamicArray<int> a(1);
    a.Set(0, 7);
    a.Reserve(8);
    ASSERT_EQ(a.GetSize(), 1);
    EXPECT_EQ(a[0], 7);
    EXPECT_THROW(a.Get(1), std::out_of_range);
    a.Reserve(3);
    EXPECT_EQ(a.GetCapacity(), 8);
    a.Resize(5);
    EXPECT_EQ(a.GetCapacity(), 8);
    EXPECT_EQ(a.Get(4), 0);
    EXPECT_THROW(a.Reserve(-1), std::invalid_argument);
    EXPECT_EQ(a.GetSize(), 5);
}

TEST(DynamicArray, ResizeRetainsPrefixAndResetsNewItems) {
    DynamicArray<int> a;
    for (int i = 0; i < 100; ++i) {
        a.Resize(i + 1);
        a.Set(i, 2 * i);
        ASSERT_GE(a.GetCapacity(), a.GetSize());
        ASSERT_LT(a.GetCapacity(), 2 * a.GetSize());
    }
    a.Resize(30);
    a.Resize(60);
    for (int i = 0; i < 60; ++i) EXPECT_EQ(a[i], i < 30 ? i * 2 : 0);
}

TEST(DynamicArray, CopySwapAndMoveAreIndependent) {
    const int values[] = {7, 9};
    DynamicArray<int> a(values, 2);
    DynamicArray<int> b = a;
    b.Set(0, 20);
    ASSERT_EQ(a[0], 7);
    a.Swap(b);
    EXPECT_EQ(a[0], 20);
    EXPECT_EQ(b[0], 7);
    DynamicArray<int> c(std::move(a));
    EXPECT_EQ(c[0], 20);
    EXPECT_EQ(a.GetSize(), 0);
    a.Resize(1);
    EXPECT_EQ(a.Get(0), 0);
    a = c;
    c.Set(0, 0);
    EXPECT_EQ(a[0], 20);
}

// Исключение при присваивании имитирует сбой во время копирования буфера.
struct Fragile {
    int value = 0;
    Fragile() = default;
    Fragile(const Fragile&) = default;
    Fragile& operator=(const Fragile& other) {
        if (other.value == -1) throw std::runtime_error("Сбой копирования");
        value = other.value;
        return *this;
    }
};

TEST(DynamicArray, CopyFailurePreservesDestination) {
    DynamicArray<Fragile> source(2);
    source[1].value = -1;
    DynamicArray<Fragile> target(1);
    target[0].value = 7;
    EXPECT_THROW(target = source, std::runtime_error);
    ASSERT_EQ(target.GetSize(), 1);
    EXPECT_EQ(target[0].value, 7);
    EXPECT_THROW(source.Resize(10), std::runtime_error);
    ASSERT_EQ(source.GetSize(), 2);
    EXPECT_EQ(source[1].value, -1);
}

TEST(MutableArraySequence, NestedCopyFailurePreservesDestination) {
    DynamicArray<MutableArraySequence<Fragile>> source(2);
    source[1].Append(Fragile{});
    source[1][0].value = -1;
    DynamicArray<MutableArraySequence<Fragile>> target(1);
    target[0].Append(Fragile{});
    target[0][0].value = 7;

    EXPECT_THROW(target = source, std::runtime_error);
    ASSERT_EQ(target.GetSize(), 1);
    ASSERT_EQ(target[0].GetLength(), 1);
    EXPECT_EQ(target[0][0].value, 7);
}

TEST(MutableArraySequence, AppendFromOwnBufferAndRemove) {
    MutableArraySequence<int> a;
    Sequence<int>& sequence = a;
    EXPECT_THROW(sequence.GetFirst(), std::out_of_range);
    EXPECT_THROW(sequence.GetLast(), std::out_of_range);
    EXPECT_THROW(a.RemoveAt(0), std::out_of_range);
    sequence.Append(2);
    sequence.Append(7);
    sequence.Append(sequence.GetFirst());
    ASSERT_EQ(sequence.GetCount(), 3);
    EXPECT_EQ(sequence.GetLast(), 2);
    a.RemoveAt(0);
    EXPECT_EQ(sequence.GetFirst(), 7);
    a.RemoveAt(1);
    EXPECT_EQ(sequence.GetLast(), 7);
    EXPECT_THROW(a.RemoveAt(-1), std::out_of_range);
    EXPECT_THROW(a.RemoveAt(1), std::out_of_range);
    ASSERT_EQ(a.GetLength(), 1);
    EXPECT_EQ(a[0], 7);
}

TEST(MutableArraySequence, FailedAppendKeepsExistingValue) {
    MutableArraySequence<Fragile> sequence;
    sequence.Append(Fragile{});
    sequence[0].value = 7;

    Fragile bad;
    bad.value = -1;
    EXPECT_THROW(sequence.Append(bad), std::runtime_error);
    ASSERT_EQ(sequence.GetLength(), 1);
    EXPECT_EQ(sequence.GetFirst().value, 7);
}

TEST(MutableArraySequence, NestedArraysOwnSeparateBuffers) {
    DynamicArray<MutableArraySequence<double>> a(2);
    a[0].Append(1.25);
    DynamicArray<MutableArraySequence<double>> b = a;
    b[0][0] = 9;
    b[1].Append(2.5);
    EXPECT_DOUBLE_EQ(a[0][0], 1.25);
    EXPECT_EQ(a[1].GetLength(), 0);
}
