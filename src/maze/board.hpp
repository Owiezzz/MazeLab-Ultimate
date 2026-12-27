#pragma once
#include "maze/map.hpp"
#include "structures/grid.hpp"

namespace mazelab {
// 只在构建和解码阶段可写，验证后通过 MazeSnapshot 发布。
class Board final : public MazeMap {
    Grid<Cell> cells_;
    Mode mode_;
    Position start_, goal_;
    Costs costs_;
    std::uint64_t version_;
public:
    Board(Size size, Mode mode, Position start, Position goal, Costs costs, std::uint64_t version);
    Size size() const override { return cells_.size(); }
    Mode mode() const override { return mode_; }
    Position start() const override { return start_; }
    Position goal() const override { return goal_; }
    Cell cell(Position p) const override { return cells_.at(p); }
    Costs costs() const override { return costs_; }
    std::uint64_t version() const override { return version_; }
    void set(Position p, Cell value) { cells_.at(p) = value; }
};

inline bool same(Position a, Position b) { return a.x == b.x && a.y == b.y; }
// 关门区域用于选钥匙，也用于检验是否存在绕门路线。
void flood(const MazeMap& map, bool unlocked, Grid<bool>& reached, Grid<Position>* parent = nullptr);
void validate(const MazeMap& map);
}
