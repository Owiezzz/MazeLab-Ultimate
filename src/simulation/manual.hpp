#pragma once
#include "controller.hpp"
#include "structures/stack.hpp"
#include "structures/maze_graph.hpp"
#include "maze/board.hpp"

namespace mazelab {
// 每次合法移动保存进入成本，撤销时由路径末项恢复完整持钥状态。
class Exploration final : public ManualSession {
    MazeSnapshot map;
    Stack<Cost> charges;
    MazeGraph graph;
    std::vector<State> route;
    Cost cost = 0;
public:
    explicit Exploration(MazeSnapshot snapshot) : map(std::move(snapshot)) {
        route.push_back({map->start(),false});
    }
    State current() const override { return route.back(); }
    bool finished() const { return same(current().position,map->goal()); }
    const std::vector<State>& path() const { return route; }
    std::size_t steps() const override { return charges.size(); }
    Cost totalCost() const override { return cost; }
    bool move(Direction dir) override {
        if (finished()) return false;
        auto transition = graph.tryMove(*map,current(),dir);
        if (!transition) return false;
        route.push_back(transition->next);
        charges.push(transition->entryCost);
        cost += transition->entryCost;
        return true;
    }
    bool undo() override {
        if (charges.empty()) return false;
        cost -= charges.top();
        charges.pop();
        route.pop_back();
        return true;
    }
};
}
