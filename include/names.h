#pragma once

#include <string>

namespace lab {

// Во всех представлениях одна нумерация. Первые 26 номеров удобнее читать как буквы.
inline std::string vertexName(int id) {
    if (id >= 0 && id < 26) return std::string(1, static_cast<char>('A' + id));
    return std::to_string(id);
}

} // namespace lab
