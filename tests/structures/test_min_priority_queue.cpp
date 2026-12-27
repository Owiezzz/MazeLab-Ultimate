#include "check.hpp"
#include "structures/min_priority_queue.hpp"

using namespace mazelab;

int main() {
    MinPriorityQueue<int> heap;
    expectError<std::out_of_range>([&] { heap.top(); });
    for (int i = 0; i < 303; ++i) heap.push((i * 53) % 101);
    CHECK(heap.size() == 303);
    for (int i = 0; i < 303; ++i) {
        CHECK(heap.top() == i / 3);
        heap.pop();
    }
    expectError<std::out_of_range>([&] { heap.pop(); });
    heap.push(1);
    heap.clear();
    CHECK(heap.empty());
}
