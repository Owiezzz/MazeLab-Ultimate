#include "check.hpp"
#include "structures/doubly_linked_list.hpp"

using namespace mazelab;

int main() {
    DoublyLinkedList<int> list;
    for (int i = 1; i <= 5; ++i) list.pushBack(i);
    list.erase(2);
    list.erase(0);
    list.erase(2);
    int order = 0;
    auto collect = [&](int value) { order = order * 10 + value; };
    list.forEach(collect);
    list.forEachReverse(collect);
    CHECK(order == 2442 && list.size() == 2);
    list.clear();
    list.pushBack(6);
    list.erase(0);
    CHECK(list.empty());
    expectError<std::out_of_range>([&] { list.erase(0); });
}
