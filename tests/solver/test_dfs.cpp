#include "common.hpp"
using namespace mazelab;
int main() {
    test::boundaries(solver::dfs);
    auto session = solver::dfs(test::weighted());
    CHECK(session->step().metrics.frontier == 2);
    auto second = session->step();
    CHECK(second.expanded->position.y == 1 && second.metrics.depth == 1);
    CHECK(session->step().metrics.depth == 2);
    auto result = test::run(solver::dfs,test::weighted());
    CHECK(result.steps == 6 && result.totalCost == 6);
    CHECK(result.metrics.peakFrontier > 1);
}
