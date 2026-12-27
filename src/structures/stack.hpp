#pragma once
#include "singly_linked_list.hpp"

namespace mazelab {
// 链栈以表头为栈顶，入栈、出栈均为 O(1)，按需分配节点。
template<class T>
class Stack {
    SinglyLinkedList<T> items_;
public:
    bool empty() const { return items_.empty(); }
    std::size_t size() const { return items_.size(); }
    void push(T value) { items_.pushFront(std::move(value)); }
    const T& top() const { return items_.front(); }
    void pop() { items_.erase(0); }
    void clear() { items_.clear(); }
};
}
