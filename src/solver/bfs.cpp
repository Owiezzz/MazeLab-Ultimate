#include "base.hpp"
#include "structures/queue.hpp"

namespace mazelab::solver {
// 先进先出保证按移动步数分层，地形费用只参与路径统计。
class Bfs final : public Base {
    Queue<State> queue;
    void advance() override {
        auto current = queue.front();
        queue.pop();
        expand(current, records[current]);
        if (same(current.position,map->goal())) return solve(current);
        graph.forEachNeighbor(*map,current,[&](Transition edge) {
            if (discover(current,edge)) queue.push(edge.next);
        });
    }
public:
    explicit Bfs(MazeSnapshot map) : Base(std::move(map)) { queue.push(start); }
};
Session bfs(MazeSnapshot map) { return std::make_unique<Bfs>(std::move(map)); }
}
