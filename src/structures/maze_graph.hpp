#pragma once
#include "maze/map.hpp"
#include <stdexcept>

namespace mazelab {
// 隐式有向图：按需计算四邻接边，手动移动与自动搜索共用判定。
class MazeGraph final : public MovementRules {
    static bool inside(Size size, Position p) {
        return p.x >= 0 && p.y >= 0 && p.x < size.width && p.y < size.height;
    }
    static int cost(Costs costs, Terrain terrain) {
        switch (terrain) {
        case Terrain::Road: return costs.road;
        case Terrain::Grass: return costs.grass;
        case Terrain::Mud: return costs.mud;
        case Terrain::Water: return costs.water;
        }
        throw std::invalid_argument("unknown terrain");
    }
public:
    // 从合法状态沿 direction 移动，返回目标状态与进入成本；无边则返回空。
    std::optional<Transition> tryMove(const MazeMap& map, State state,
                                      Direction direction) const override {
        auto p = state.position;
        if (!inside(map.size(), p) || map.cell(p).wall) return std::nullopt;
        switch (direction) {
        case Direction::North: --p.y; break;
        case Direction::East: ++p.x; break;
        case Direction::South: ++p.y; break;
        case Direction::West: --p.x; break;
        default: return std::nullopt;
        }
        if (!inside(map.size(), p)) return std::nullopt;
        const Cell target = map.cell(p);
        if (target.wall || (target.feature == Feature::Door && !state.hasKey))
            return std::nullopt;
        const bool hasKey = state.hasKey || target.feature == Feature::Key;
        const int weight = map.mode() == Mode::Weighted ? cost(map.costs(), target.terrain) : 1;
        if (weight <= 0) throw std::invalid_argument("nonpositive entry cost");
        return Transition{{p, hasKey}, weight};
    }

    // 按北、东、南、西的固定顺序枚举出边，便于复现实验。
    template<class Visit>
    void forEachNeighbor(const MazeMap& map, State state, Visit visit) const {
        for (auto direction : {Direction::North, Direction::East, Direction::South, Direction::West}) {
            if (auto edge = tryMove(map, state, direction)) visit(*edge);
        }
    }
};
}
