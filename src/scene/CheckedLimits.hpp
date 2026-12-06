#pragma once
#include <cstddef>
#include <stdexcept>

inline size_t checkedTotal(size_t current, size_t addition, size_t maximum, const char* message) {
    if (current > maximum || addition > maximum - current) throw std::overflow_error(message);
    return current + addition;
}
