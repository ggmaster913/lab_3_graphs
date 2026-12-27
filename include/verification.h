#pragma once

#include "algorithms.h"

namespace lab {

inline constexpr int referenceLimit = 80;

// Сверяет два поиска, все маршруты и разбиение. На малом графе добавляет
// независимую матричную проверку. При расхождении сообщает причину исключением.
template<class W>
void verify(const Graph<W>& g, int source);

} // namespace lab

#include "verification.tpp"
