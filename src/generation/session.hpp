#pragma once
#include "maze/map.hpp"
#include <vector>

namespace mazelab {
struct GenerationConfig {
    Size size;
    Mode mode;
    Generator generator;
    std::uint32_t seed;
    unsigned extraPassages = 0;
    std::optional<Position> start, goal;
    Costs costs;
};
struct CellChange { Position position; Cell value; };
struct GenerationDelta { std::vector<CellChange> changes; bool complete; };
class IGeneratorSession {
public:
    virtual ~IGeneratorSession() = default;
    // 推进一次生成操作，返回本步改变的格子。
    virtual GenerationDelta step() = 0;
    // 完成前为空，完成后返回通过可解性验证的地图。
    virtual MazeSnapshot result() const = 0;
};
std::unique_ptr<IGeneratorSession> createGenerator(const GenerationConfig&);
}
