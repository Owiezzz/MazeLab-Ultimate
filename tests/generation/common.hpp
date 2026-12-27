#pragma once
#include "../structures/check.hpp"
#include "generation/base.hpp"

namespace mazelab {
// 从全墙重放事件，独立核对每格和生成树边数。
inline MazeSnapshot run(IGeneratorSession& session, Size size) {
    CHECK(!session.result());
    Board replay(size, Mode::Classic, {}, {}, {}, 0);
    for (int i = 0; i <= size.width * size.height + 1; ++i) {
        auto delta = session.step();
        for (auto change : delta.changes) replay.set(change.position, change.value);
        if (!delta.complete) continue;
        auto map = session.result();
        CHECK(map && session.step().changes.empty());
        validate(*map);
        for (int y = 0; y < size.height; ++y)
            for (int x = 0; x < size.width; ++x) {
                auto a = map->cell({x,y}), b = replay.cell({x,y});
                CHECK(a.wall == b.wall && a.feature == b.feature && a.terrain == b.terrain);
            }
        return map;
    }
    throw std::runtime_error("Session did not finish");
}

inline void testTree(Generator kind, std::unique_ptr<IGeneratorSession> (*make)(const GenerationConfig&)) {
    for (Size size : {Size{1,1}, {1,10}, {7,1}, {12,8}, {17,13}, {60,41}}) {
        for (unsigned seed = 0; seed < 12; ++seed) {
            GenerationConfig config{size, Mode::Classic, kind, seed, 0};
            auto a = run(*make(config),size);
            auto b = run(*make(config),size);
            int vertices = 0, edges = 0;
            for (int y = 0; y < size.height; ++y)
                for (int x = 0; x < size.width; ++x) {
                    CHECK(a->cell({x,y}).wall == b->cell({x,y}).wall);
                    if (a->cell({x,y}).wall) continue;
                    ++vertices;
                    if (x && !a->cell({x-1,y}).wall) ++edges;
                    if (y && !a->cell({x,y-1}).wall) ++edges;
                }
            CHECK(edges == vertices - 1);
        }
    }
}
}
