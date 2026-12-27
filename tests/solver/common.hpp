#pragma once
#include "../structures/check.hpp"
#include "solver/base.hpp"
#include <algorithm>
#include <cstdlib>

namespace mazelab::test {
inline auto openMap(Size size, Mode mode, Position goal, Costs costs = {}) {
    auto board = std::make_shared<Board>(size,mode,Position{},goal,costs,1);
    for (int y = 0; y < size.height; ++y)
        for (int x = 0; x < size.width; ++x) board->set({x,y},{});
    return board;
}

inline auto weighted() {
    auto map = openMap({5,2},Mode::Weighted,{4,0});
    for (int x = 1; x < 4; ++x) map->set({x,0},{false,Terrain::Water,Feature::None});
    return map;
}

inline auto locked() {
    auto map = openMap({5,2},Mode::KeyLock,{4,0});
    for (int x = 0; x < 5; ++x) map->set({x,1},{true});
    map->set({1,1},{false,Terrain::Road,Feature::Key});
    map->set({2,0},{false,Terrain::Road,Feature::Door});
    return map;
}

// 独立逐格检查相邻性、门禁、拾钥时机和进入费用。
inline void verify(const MazeMap& map, const SearchResult& result) {
    CHECK(result.status == RunState::Solved && !result.path.empty());
    CHECK(same(result.path.front().position,map.start()) && !result.path.front().hasKey);
    CHECK(same(result.path.back().position,map.goal()));
    CHECK(result.steps == result.path.size()-1);
    Cost cost = 0;
    auto c = map.costs();
    int prices[] = {c.road,c.grass,c.mud,c.water};
    for (std::size_t i = 1; i < result.path.size(); ++i) {
        auto prev = result.path[i-1], next = result.path[i];
        auto a = prev.position, b = next.position;
        CHECK(std::abs(a.x-b.x)+std::abs(a.y-b.y) == 1);
        auto cell = map.cell(b);
        CHECK(!cell.wall && (cell.feature != Feature::Door || prev.hasKey));
        CHECK(next.hasKey == (prev.hasKey || cell.feature == Feature::Key));
        cost += map.mode() == Mode::Weighted ? prices[int(cell.terrain)] : 1;
    }
    CHECK(result.totalCost == cost);
}

using Factory = solver::Session (*)(MazeSnapshot);
inline SearchResult run(Factory make, MazeSnapshot map, bool reachable = true) {
    auto session = make(map);
    CHECK(!session->result());
    std::size_t frontier = 0, peak = 0;
    std::chrono::nanoseconds elapsed{};
    for (int i = 1; i <= 2 * map->size().width * map->size().height; ++i) {
        auto delta = session->step();
        CHECK(delta.expanded && delta.metrics.expanded == std::size_t(i));
        for (auto change : delta.frontierChanges) {
            if (change.added) ++frontier;
            else {
                CHECK(frontier > 0);
                --frontier;
            }
            peak = std::max(peak,frontier);
        }
        CHECK(delta.metrics.frontier == frontier && delta.metrics.peakFrontier == peak);
        CHECK(delta.metrics.elapsed >= elapsed);
        elapsed = delta.metrics.elapsed;
        if (delta.status == RunState::Running) {
            CHECK(!session->result());
            continue;
        }
        auto result = session->result().value();
        CHECK(result.status == delta.status && result.metrics.elapsed == elapsed);
        auto again = session->step();
        CHECK(!again.expanded && again.frontierChanges.empty() && again.metrics.elapsed == elapsed);
        if (reachable) verify(*map,result);
        else {
            CHECK(result.status == RunState::Exhausted && result.path.empty());
            CHECK(!result.steps && !result.totalCost);
        }
        return result;
    }
    throw std::runtime_error("Search exceeded state space");
}

inline void boundaries(Factory make, bool keys = true) {
    auto zero = run(make,openMap({1,1},Mode::Classic,{}));
    CHECK(zero.steps == 0 && zero.totalCost == 0);
    auto blocked = openMap({3,1},Mode::Classic,{2,0});
    blocked->set({1,0},{true});
    run(make,blocked,false);
    if (keys) {
        auto key = locked();
        auto result = run(make,key);
        CHECK(result.steps >= 6);
        key->set({1,1},{true});
        run(make,key,false);
    }
}
}
