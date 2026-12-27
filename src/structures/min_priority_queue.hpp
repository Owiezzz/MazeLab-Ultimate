#pragma once
#include "buffer.hpp"
#include <functional>

namespace mazelab {
// 二叉最小堆：Less(a,b) 为真表示 a 应先出队。相同优先级可重复。
template<class T, class Less = std::less<T>>
class MinPriorityQueue {
    detail::Buffer<T> data_;
    std::size_t size_ = 0;
    Less less_;
public:
    explicit MinPriorityQueue(Less less = {}) : less_(std::move(less)) {}
    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    const T& top() const {
        if (empty()) throw std::out_of_range("empty heap");
        return *data_[0];
    }
    // 末尾插入后沿父链上浮，恢复堆序。
    void push(T value) {
        if (size_ == data_.capacity) data_.grow(0);
        auto i = size_;
        data_[i].emplace(std::move(value));
        ++size_;
        while (i > 0) {
            const auto parent = (i - 1) / 2;
            if (!less_(*data_[i], *data_[parent])) break;
            std::swap(*data_[i], *data_[parent]);
            i = parent;
        }
    }
    // 末项补根，每轮选择两个孩子中优先级更高的一个交换。
    void pop() {
        if (empty()) throw std::out_of_range("empty heap");
        --size_;
        if (size_) std::swap(*data_[0], *data_[size_]);
        data_[size_].reset();
        std::size_t i = 0;
        while (i < size_ / 2) {
            auto child = 2 * i + 1;
            if (child + 1 < size_ && less_(*data_[child + 1], *data_[child])) ++child;
            if (!less_(*data_[child], *data_[i])) break;
            std::swap(*data_[child], *data_[i]);
            i = child;
        }
    }
    void clear() { while (size_) data_[--size_].reset(); }
};
}
