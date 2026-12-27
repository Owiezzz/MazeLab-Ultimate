#pragma once
#include "buffer.hpp"

namespace mazelab {
// 循环队列用元素数区分队空和队满；出队立即释放该槽的对象。
template<class T>
class Queue {
    detail::Buffer<T> data_;
    std::size_t head_ = 0;
    std::size_t size_ = 0;
public:
    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    const T& front() const {
        if (empty()) throw std::out_of_range("empty queue");
        return *data_[head_];
    }
    void push(T value) {
        if (size_ == data_.capacity) {
            data_.grow(head_);
            head_ = 0;
        }
        data_[(head_ + size_) % data_.capacity].emplace(std::move(value));
        ++size_;
    }
    void pop() {
        if (empty()) throw std::out_of_range("empty queue");
        data_[head_].reset();
        head_ = (head_ + 1) % data_.capacity;
        --size_;
    }
    void clear() { while (!empty()) pop(); }
};
}
