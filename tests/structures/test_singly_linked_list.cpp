#include "check.hpp"
#include "structures/singly_linked_list.hpp"

using namespace mazelab;

int main() {
    SinglyLinkedList<int> list;
    expectError<std::out_of_range>([&] { list.front(); });
    list.pushFront(2);
    list.pushFront(1);
    list.pushBack(3);
    list.erase(1);
    list.erase(1);
    list.pushBack(4);
    int order = 0;
    list.forEach([&](int value) { order = order * 10 + value; });
    CHECK(order == 14 && list.size() == 2);
    list.erase(0);
    CHECK(list.front() == 4);
    list.erase(0);
    CHECK(list.empty());
    expectError<std::out_of_range>([&] { list.erase(0); });
}
