#include "optimal.hpp"
using namespace mazelab;
int main() {
    test::optimal(solver::astar);
    auto map = test::openMap({7,3},Mode::Weighted,{6,2},{7,3,5,9});
    auto session = solver::astar(map);
    Cost last = 0;
    while (!session->result()) {
        auto delta = session->step();
        auto p = delta.expanded->position;
        auto stats = delta.metrics;
        CHECK(stats.h == 3*(6-p.x+2-p.y));
        CHECK(stats.f.value() == stats.g.value() + stats.h.value());
        CHECK(*stats.f >= last);
        last = *stats.f;
    }
    CHECK(last == 56);
}
