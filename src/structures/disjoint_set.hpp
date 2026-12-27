#pragma once
#include <memory>
#include <stdexcept>

namespace mazelab {
// Kruskal 的连通分量索引。每个根记录集合大小。
class DisjointSet {
    struct Entry { std::size_t parent, size; };
    std::size_t count_;
    std::unique_ptr<Entry[]> entries_;
public:
    explicit DisjointSet(std::size_t count)
        : count_(count), entries_(std::make_unique<Entry[]>(count)) {
        for (std::size_t i = 0; i < count; ++i) entries_[i] = {i, 1};
    }
    DisjointSet(const DisjointSet&) = delete;
    DisjointSet& operator=(const DisjointSet&) = delete;
    // 路径折半，返回代表元素。
    std::size_t find(std::size_t i) {
        if (i >= count_) throw std::out_of_range("set index");
        while (entries_[i].parent != i) {
            auto& parent = entries_[i].parent;
            parent = entries_[parent].parent;
            i = parent;
        }
        return i;
    }
    // 小树接到大树下；原本连通时返回 false。
    bool unite(std::size_t a, std::size_t b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        if (entries_[a].size < entries_[b].size) std::swap(a, b);
        entries_[b].parent = a;
        entries_[a].size += entries_[b].size;
        return true;
    }
};
}
