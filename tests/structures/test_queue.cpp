#include "check.hpp"
#include "structures/queue.hpp"

using namespace mazelab;

int main() {
    Queue<int> queue;
    expectError<std::out_of_range>([&] { queue.front(); });
    for (int i = 0; i < 8; ++i) queue.push(i);
    for (int i = 0; i < 5; ++i) queue.pop();
    for (int i = 8; i < 1000; ++i) queue.push(i);
    CHECK(queue.size() == 995);
    for (int i = 5; i < 1000; ++i) {
        CHECK(queue.front() == i);
        queue.pop();
    }
    expectError<std::out_of_range>([&] { queue.pop(); });
    queue.push(8);
    queue.clear();
    CHECK(queue.empty());
}
