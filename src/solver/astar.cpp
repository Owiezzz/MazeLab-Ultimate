#include "weighted.hpp"
#include <algorithm>
#include <cstdlib>

namespace mazelab::solver {
class AStar final : public Weighted {
    Cost unit = 1;
    // 四邻接一步最多缩短一格曼哈顿距离。最低进入费用给出一致下界，
    // 忽略门和绕路仍不会高估，因此已关闭状态无需重新打开。
    Cost estimate(Position p) const {
        const auto goal = map->goal();
        return unit * (std::abs(p.x-goal.x) + std::abs(p.y-goal.y));
    }
    Cost priority(State state, Cost cost) const override {
        return cost + estimate(state.position);
    }
    void advance() override {
        auto current = takeMinimum();
        auto& metrics = event.metrics;
        metrics.h = estimate(current.position);
        metrics.f = *metrics.g + *metrics.h;
        if (same(current.position,map->goal())) return solve(current);
        relaxNeighbors(current);
    }
public:
    explicit AStar(MazeSnapshot input) : Weighted(std::move(input)) {
        if (map->mode() == Mode::Weighted) {
            const auto c = map->costs();
            unit = std::min({c.road,c.grass,c.mud,c.water});
        }
        initialize();
    }
};
Session astar(MazeSnapshot map) { return std::make_unique<AStar>(std::move(map)); }
}
