#pragma once
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace mazelab {
// 历史记录按时间追加，前后链接分别支持倒序与正序浏览。
template<class T>
class DoublyLinkedList {
    struct Node { T value; Node* prev; Node* next; };
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;

public:
    DoublyLinkedList() = default;
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    ~DoublyLinkedList() { clear(); }

    bool empty() const { return !head_; }
    std::size_t size() const { return size_; }
    void pushBack(T value) {
        auto* node = new Node{std::move(value), tail_, nullptr};
        if (tail_) tail_->next = node;
        else head_ = node;
        tail_ = node;
        ++size_;
    }
    // 摘除指定下标的节点，两侧链接与首尾指针同步更新。
    void erase(std::size_t index) {
        if (index >= size_) throw std::out_of_range("history index");
        auto* node = head_;
        for (std::size_t i = 0; i < index; ++i) node = node->next;
        if (node->prev) node->prev->next = node->next;
        else head_ = node->next;
        if (node->next) node->next->prev = node->prev;
        else tail_ = node->prev;
        delete node;
        --size_;
    }
    void clear() { while (head_) erase(0); }
    template<class Visit>
    void forEach(Visit visit) const {
        for (const Node* node = head_; node; node = node->next) visit(node->value);
    }
    template<class Visit>
    void forEachReverse(Visit visit) const {
        for (const Node* node = tail_; node; node = node->prev) visit(node->value);
    }
};
}
