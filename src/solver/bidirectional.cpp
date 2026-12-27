#include "base.hpp"
#include "structures/queue.hpp"

namespace mazelab::solver {
// 两侧各自按层推进。只有未扩展层深度之和达到最优候选时才拼接路径。
class Bidirectional final : public Base {
    Records reverse;
    Queue<State> forwardQueue, reverseQueue;
    std::optional<std::size_t> best;
    State meeting{};

    void consider(State state) {
        const auto& a = records[state];
        const auto& b = reverse[state];
        if (a.cost < 0 || b.cost < 0) return;
        auto length = a.depth + b.depth;
        if (!best || length < *best) {
            best = length;
            meeting = state;
        }
    }

    void advance() override {
        bool forward = records[forwardQueue.front()].depth <= reverse[reverseQueue.front()].depth;
        auto side = forward ? Side::Forward : Side::Reverse;
        auto& queue = forward ? forwardQueue : reverseQueue;
        auto& seen = forward ? records : reverse;
        auto current = queue.front();
        queue.pop();
        auto& source = seen[current];
        expand(current,source,side);
        consider(current);
        if (!same(map->start(),map->goal())) {
            graph.forEachNeighbor(*map,current,[&](Transition edge) {
                auto& child = seen[edge.next];
                if (child.cost >= 0) return;
                child = {current,source.cost+1,source.depth+1};
                queue.push(edge.next);
                added(edge.next,side);
                consider(edge.next);
            });
        }
        if (forwardQueue.empty() || reverseQueue.empty()) {
            if (best) solve(meeting,&reverse);
            else event.status = RunState::Exhausted;
            return;
        }
        const auto lower = records[forwardQueue.front()].depth + reverse[reverseQueue.front()].depth;
        if (best && lower >= *best) solve(meeting,&reverse);
    }
public:
    explicit Bidirectional(MazeSnapshot input) : Base(std::move(input)), reverse(*map) {
        State goal{map->goal(),false};
        reverse[goal].cost = 0;
        forwardQueue.push(start);
        reverseQueue.push(goal);
        added(goal,Side::Reverse);
    }
};
Session bidirectional(MazeSnapshot map) {
    return std::make_unique<Bidirectional>(std::move(map));
}
}
