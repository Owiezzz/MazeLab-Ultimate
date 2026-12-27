#include "check.hpp"
#include "structures/stack.hpp"

using namespace mazelab;

int main() {
    Stack<int> stack;
    expectError<std::out_of_range>([&] { stack.top(); });
    for (int i = 0; i < 5000; ++i) stack.push(i);
    CHECK(stack.size() == 5000);
    for (int i = 4999; i >= 0; --i) {
        CHECK(stack.top() == i);
        stack.pop();
    }
    expectError<std::out_of_range>([&] { stack.pop(); });
    stack.push(1);
    stack.clear();
    stack.clear();
    CHECK(stack.empty());
}
