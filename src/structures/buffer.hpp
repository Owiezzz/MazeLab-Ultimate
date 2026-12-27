#pragma once
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

namespace mazelab::detail {
// 自管连续槽位，空槽无需构造 T。队列与堆共享容量管理。
template<class T>
class Buffer {
    using Slot = std::optional<T>;
    std::unique_ptr<Slot[]> slots_;
public:
    std::size_t capacity = 0;
    Buffer() = default;
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    Slot& operator[](std::size_t index) { return slots_[index]; }
    const Slot& operator[](std::size_t index) const { return slots_[index]; }

    // 仅在满载时调用，从 first 开始按逻辑顺序铺平到新数组。
    void grow(std::size_t first) {
        const auto next = capacity ? capacity * 2 : 8;
        if (next <= capacity) throw std::length_error("capacity overflow");
        auto larger = std::make_unique<Slot[]>(next);
        for (std::size_t i = 0; i < capacity; ++i) {
            larger[i].emplace(std::move_if_noexcept(*slots_[(first + i) % capacity]));
        }
        slots_ = std::move(larger);
        capacity = next;
    }
};
}
