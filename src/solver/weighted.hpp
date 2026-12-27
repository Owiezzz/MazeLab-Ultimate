#pragma once
#include "base.hpp"
#include "structures/min_priority_queue.hpp"

namespace mazelab::solver {
// 两种正权搜索共享松弛和过期项处理。相同优先级按发现顺序出堆。
class Weighted : public Base {
    struct Entry {
        State state;
        Cost cost, priority;
        std::size_t order;
        bool operator<(const Entry& other) const {
            if (priority != other.priority) return priority < other.priority;
            return order < other.order;
        }
    };
    MinPriorityQueue<Entry> heap;
    std::size_t order = 0;
    virtual Cost priority(State state, Cost cost) const = 0;
protected:
    explicit Weighted(MazeSnapshot input) : Base(std::move(input)) {}
    void initialize() { heap.push({start,0,priority(start,0),order++}); }

    // 优先级降低时插入新项。旧副本不计入开放状态，也不消耗单步。
    State takeMinimum() {
        while (!heap.empty()) {
            auto item = heap.top();
            heap.pop();
            auto& record = records[item.state];
            if (record.closed || record.cost != item.cost) continue;
            expand(item.state,record);
            return item.state;
        }
        throw std::logic_error("Missing active heap entry");
    }
    void relaxNeighbors(State current) {
        auto& source = records[current];
        graph.forEachNeighbor(*map,current,[&](Transition edge) {
            auto& child = records[edge.next];
            const Cost cost = source.cost + edge.entryCost;
            if (child.closed || (child.cost >= 0 && child.cost <= cost)) return;
            if (child.cost < 0) added(edge.next);
            child = {current,cost,source.depth+1};
            heap.push({edge.next,cost,priority(edge.next,cost),order++});
        });
    }
};
}
