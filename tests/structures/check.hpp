#pragma once
#include <stdexcept>

#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(#expr); } while (false)

template<class Error, class Operation>
void expectError(Operation operation) {
    try {
        operation();
    } catch (const Error&) {
        return;
    }
    throw std::runtime_error("Expected exception was not thrown");
}
