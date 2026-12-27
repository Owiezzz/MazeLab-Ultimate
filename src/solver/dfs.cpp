#include "base.hpp"
#include "structures/stack.hpp"

namespace mazelab::solver {
// 显式栈保存待扩展状态。后入栈的分支先深入，深度由父链决定。
class Dfs final : public Base {
    Stack<State> pending;
    void advance() override {
        auto current = pending.top();
        pending.pop();
        expand(current, records[current]);
        if (same(current.position,map->goal())) return solve(current);
        graph.forEachNeighbor(*map,current,[&](Transition edge) {
            if (discover(current,edge)) pending.push(edge.next);
        });
    }
public:
    explicit Dfs(MazeSnapshot map) : Base(std::move(map)) { pending.push(start); }
};
Session dfs(MazeSnapshot map) { return std::make_unique<Dfs>(std::move(map)); }
}
