#pragma once
#include "session.hpp"
#include "maze/board.hpp"
#include <random>

namespace mazelab::generation {
struct Edge { Position from, to; };
class Base : public IGeneratorSession {
    bool started_ = false, complete_ = false;
    void finish();
    void connect(Position p);
    void decorate();
protected:
    GenerationDelta delta_;
    GenerationConfig config;
    std::mt19937 rng;
    std::shared_ptr<Board> board;
    explicit Base(const GenerationConfig& input);
    // 房间位于偶数坐标，相邻房间中间留一格墙。
    std::vector<Position> neighbors(Position p) const;
    std::size_t pick(std::size_t count);
    void write(Position p, Cell cell);
    virtual std::optional<Edge> nextEdge() = 0;
public:
    GenerationDelta step() override;
    MazeSnapshot result() const override { return complete_ ? board : nullptr; }
};
std::unique_ptr<IGeneratorSession> dfs(const GenerationConfig&);
std::unique_ptr<IGeneratorSession> prim(const GenerationConfig&);
std::unique_ptr<IGeneratorSession> kruskal(const GenerationConfig&);
}
