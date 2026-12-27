#pragma once
#include "common.hpp"
#include <random>

namespace mazelab::test {
// 小图独立参照：反复扫描全部相邻格直至距离稳定，不调用堆或搜索会话。
inline Cost referenceCost(const MazeMap& map) {
    auto size = map.size();
    Grid<Cost> distance(size);
    auto c = map.costs();
    int prices[] = {c.road,c.grass,c.mud,c.water};
    for (int y = 0; y < size.height; ++y)
        for (int x = 0; x < size.width; ++x) distance.at({x,y}) = -1;
    distance.at(map.start()) = 0;
    bool changed = true;
    while (changed) {
        changed = false;
        for (int y = 0; y < size.height; ++y)
            for (int x = 0; x < size.width; ++x) {
                Position p{x,y};
                auto cell = map.cell(p);
                if (cell.wall) continue;
                for (Position q : {Position{x-1,y},{x+1,y},{x,y-1},{x,y+1}}) {
                    if (!distance.contains(q) || distance.at(q) < 0) continue;
                    auto cost = distance.at(q) + prices[int(cell.terrain)];
                    if (distance.at(p) < 0 || distance.at(p) > cost) {
                        distance.at(p) = cost;
                        changed = true;
                    }
                }
            }
    }
    return distance.at(map.goal());
}

inline void optimal(Factory make) {
    boundaries(make);
    CHECK(run(make,locked()).steps == 6);
    auto result = run(make,weighted());
    CHECK(result.totalCost == 6 && result.steps == 6);
    std::mt19937 rng(712);
    for (int i = 0; i < 100; ++i) {
        auto map = openMap({8,6},Mode::Weighted,{7,5},{7,2,13,4});
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < 8; ++x) {
                Position p{x,y};
                bool wall = rng()%5 == 0 && !same(p,map->start()) && !same(p,map->goal());
                map->set(p,{wall,Terrain(rng()%4),Feature::None});
            }
        auto expected = referenceCost(*map);
        auto actual = run(make,map,expected >= 0);
        CHECK(actual.totalCost.value_or(-1) == expected);
    }
}
}
