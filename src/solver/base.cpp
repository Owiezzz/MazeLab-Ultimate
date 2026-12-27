#include "base.hpp"
#include "structures/stack.hpp"
#include <algorithm>

namespace mazelab::solver {
Base::Base(MazeSnapshot input) : map(std::move(input)), records(*map), start{map->start(),false} {
    records[start].cost = 0;
    event.status = RunState::Ready;
    added(start);
}

void Base::added(State state, Side side) {
    event.frontierChanges.push_back({state,side,true});
    auto& m = event.metrics;
    ++m.frontier;
    if (side == Side::Reverse) ++m.reverseFrontier;
    m.peakFrontier = std::max(m.peakFrontier, m.frontier);
}

void Base::expand(State state, Record& record, Side side) {
    record.closed = true;
    event.expanded = state;
    event.side = side;
    event.frontierChanges.push_back({state,side,false});
    --event.metrics.frontier;
    ++event.metrics.expanded;
    if (side == Side::Reverse) {
        --event.metrics.reverseFrontier;
        ++event.metrics.reverseExpanded;
    }
    event.metrics.depth = record.depth;
    event.metrics.g = record.cost;
}

bool Base::discover(State parent, Transition edge) {
    auto& child = records[edge.next];
    if (child.cost >= 0) return false;
    auto& source = records[parent];
    child = {parent,source.cost + edge.entryCost,source.depth + 1};
    added(edge.next);
    return true;
}

// 先把起点侧父链反转，若有反向记录则从交点的下一个状态接到终点。
void Base::solve(State meeting, Records* reverse) {
    Stack<State> chain;
    auto state = meeting;
    while (records[state].depth) {
        chain.push(state);
        state = records[state].parent;
    }
    final_.emplace();
    auto& path = final_->path;
    path.push_back(state);
    while (!chain.empty()) {
        path.push_back(chain.top());
        chain.pop();
    }
    Cost cost = records[meeting].cost;
    if (reverse) {
        cost += (*reverse)[meeting].cost;
        state = meeting;
        while ((*reverse)[state].depth) {
            state = (*reverse)[state].parent;
            path.push_back(state);
        }
    }
    final_->steps = path.size() - 1;
    final_->totalCost = cost;
    event.status = RunState::Solved;
}

// 首步一并发送初始化入队事件。终态重复调用不再扩展和计时。
SearchDelta Base::step() {
    if (final_) return {event.status,event.side,std::nullopt,{},event.metrics};
    auto begin = std::chrono::steady_clock::now();
    event.status = RunState::Running;
    advance();
    if (!final_ && (!event.metrics.frontier || event.status == RunState::Exhausted)) {
        final_.emplace();
        event.status = RunState::Exhausted;
    }
    event.metrics.elapsed += std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - begin);
    if (final_) {
        final_->status = event.status;
        final_->metrics = event.metrics;
    }
    SearchDelta delta{event.status,event.side,event.expanded,{},event.metrics};
    delta.frontierChanges.swap(event.frontierChanges);
    return delta;
}
}
