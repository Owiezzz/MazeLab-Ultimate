#include "common.hpp"
using namespace mazelab;
int main() {
    test::boundaries(solver::bidirectional,false);
    auto session = solver::bidirectional(test::openMap({7,2},Mode::Classic,{6,1}));
    auto first = session->step();
    CHECK(first.side == Side::Forward && first.metrics.reverseFrontier == 1);
    auto second = session->step();
    CHECK(second.side == Side::Reverse && second.metrics.reverseExpanded == 1);
    CHECK(second.metrics.reverseFrontier == 2 && second.metrics.frontier == 4);
    // 穷举 3×3 固定端点间的全部障碍组合，包含环路、单通道与断路。
    for (int mask = 0; mask < 128; ++mask) {
        auto map = test::openMap({3,3},Mode::Classic,{2,2});
        for (int i = 1; i < 8; ++i)
            if (mask & (1 << (i-1))) map->set({i%3,i/3},{true});
        Grid<bool> seen(map->size());
        flood(*map,true,seen);
        bool reachable = seen.at(map->goal());
        auto expected = test::run(solver::bfs,map,reachable);
        auto actual = test::run(solver::bidirectional,map,reachable);
        CHECK(actual.steps == expected.steps && actual.totalCost == expected.totalCost);
    }
}
