#pragma once
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace mazelab {
// 链表独占节点，尾指针使地图目录追加为常数时间。
template<class T>
class SinglyLinkedList {
    struct Node { T value; Node* next; };
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;

public:
    SinglyLinkedList() = default;
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;
    ~SinglyLinkedList() { clear(); }

    bool empty() const { return !head_; }
    std::size_t size() const { return size_; }
    const T& front() const {
        if (empty()) throw std::out_of_range("empty list");
        return head_->value;
    }
    void pushFront(T value) {
        head_ = new Node{std::move(value), head_};
        if (!tail_) tail_ = head_;
        ++size_;
    }
    void pushBack(T value) {
        auto* node = new Node{std::move(value), nullptr};
        if (tail_) tail_->next = node;
        else head_ = node;
        tail_ = node;
        ++size_;
    }
    // 删除从零开始的第 index 项，同时修正尾节点。
    void erase(std::size_t index) {
        if (index >= size_) throw std::out_of_range("list index");
        Node* previous = nullptr;
        auto* node = head_;
        for (std::size_t i = 0; i < index; ++i) {
            previous = node;
            node = node->next;
        }
        if (previous) previous->next = node->next;
        else head_ = node->next;
        if (node == tail_) tail_ = previous;
        delete node;
        --size_;
    }
    void clear() { while (head_) erase(0); }
    template<class Visit>
    void forEach(Visit visit) const {
        for (const Node* node = head_; node; node = node->next) visit(node->value);
    }
};
}
