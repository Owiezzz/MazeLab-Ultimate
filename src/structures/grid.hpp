#pragma once
#include "core/types.hpp"
#include <limits>
#include <memory>
#include <stdexcept>

namespace mazelab {
// 行优先连续数组。外部坐标顺序为 x、y，内部按行跨度定位。
template<class T>
class Grid {
    Size size_;
    std::unique_ptr<T[]> cells_;
    std::size_t index(Position p) const {
        if (!contains(p)) throw std::out_of_range("grid position");
        return static_cast<std::size_t>(p.y) * size_.width + p.x;
    }
public:
    explicit Grid(Size size) : size_(size) {
        if (size.width <= 0 || size.height <= 0)
            throw std::invalid_argument("nonpositive grid size");
        const auto width = static_cast<std::size_t>(size.width);
        const auto height = static_cast<std::size_t>(size.height);
        if (width > std::numeric_limits<std::size_t>::max() / sizeof(T) / height)
            throw std::length_error("grid byte size overflow");
        cells_ = std::make_unique<T[]>(width * height);
    }
    Grid(const Grid&) = delete;
    Grid& operator=(const Grid&) = delete;
    Size size() const { return size_; }
    bool contains(Position p) const {
        return p.x >= 0 && p.y >= 0 && p.x < size_.width && p.y < size_.height;
    }
    T& at(Position p) { return cells_[index(p)]; }
    const T& at(Position p) const { return cells_[index(p)]; }
};
}
