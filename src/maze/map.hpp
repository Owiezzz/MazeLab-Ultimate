#pragma once
#include "core/types.hpp"
#include <memory>
#include <optional>

namespace mazelab {
// 快照发布后不可修改。坐标以左上为原点，cell 接受界内坐标。
class MazeMap {
public:
    virtual ~MazeMap() = default;
    virtual Size size() const = 0;
    virtual Mode mode() const = 0;
    virtual Position start() const = 0;
    virtual Position goal() const = 0;
    virtual Cell cell(Position position) const = 0;
    virtual Costs costs() const = 0;
    virtual std::uint64_t version() const = 0;
};
using MazeSnapshot = std::shared_ptr<const MazeMap>;
struct Transition { State next; Cost entryCost; };
class MovementRules {
public:
    virtual ~MovementRules() = default;
    // 越界、撞墙或无钥匙进门返回空；成功时费用按进入格计算。
    virtual std::optional<Transition> tryMove(const MazeMap&, State, Direction) const = 0;
};
}
