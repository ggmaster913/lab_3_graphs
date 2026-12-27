#pragma once

#include "collections/MutableArraySequence.h"

namespace lab {

enum class StepKind {
    Source, Settle, Discover, Improve, Pass, Stable,
    Component, Enqueue, Dequeue
};

// В журнале только числа. Имена вершин и текст выбирает приложение.
template<class W>
struct Step {
    StepKind kind;
    int vertex = -1;  // Для Pass здесь номер прохода, начиная с 1.
    int to = -1;      // Для Component здесь номер группы, начиная с 1.
    W value{};        // Зафиксированное или новое расстояние.
    W previous{};     // Используется только при Improve.
    W base{};         // Для Discover и Improve выполняется base + weight = value.
    W weight{};
};

template<class W>
using Trace = MutableArraySequence<Step<W>>;

} // namespace lab
