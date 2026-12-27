#pragma once
#include "board.hpp"

namespace mazelab {
// 在副本上提交端点、费用及可选笔刷，验证失败时原快照仍可用。
inline MazeSnapshot editMap(const MazeMap& input, Position start, Position goal, Costs costs,
                            std::optional<Position> brush = {}, Terrain terrain = Terrain::Road) {
    auto size = input.size();
    auto board = std::make_shared<Board>(size,input.mode(),start,goal,costs,input.version()+1);
    for (int y = 0; y < size.height; ++y)
        for (int x = 0; x < size.width; ++x)
            board->set({x,y},input.cell({x,y}));
    if (brush) {
        auto cell = board->cell(*brush);
        if (input.mode() != Mode::Weighted || cell.wall)
            throw std::invalid_argument("Select a walkable terrain cell");
        cell.terrain = terrain;
        board->set(*brush,cell);
    }
    validate(*board);
    return board;
}
}
