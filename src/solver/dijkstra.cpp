#include "weighted.hpp"

namespace mazelab::solver {
// 按实际累计费用出堆，终点第一次有效出堆时费用已最小。
class Dijkstra final : public Weighted {
    Cost priority(State, Cost cost) const override { return cost; }
    void advance() override {
        auto current = takeMinimum();
        if (same(current.position,map->goal())) return solve(current);
        relaxNeighbors(current);
    }
public:
    explicit Dijkstra(MazeSnapshot map) : Weighted(std::move(map)) { initialize(); }
};
Session dijkstra(MazeSnapshot map) { return std::make_unique<Dijkstra>(std::move(map)); }
}
