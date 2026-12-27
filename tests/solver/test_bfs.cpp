#include "common.hpp"
using namespace mazelab;
int main() {
    test::boundaries(solver::bfs);
    auto result = test::run(solver::bfs,test::weighted());
    CHECK(result.steps == 4 && result.totalCost == 19);
    CHECK(test::run(solver::bfs,test::locked()).steps == 6);
    auto session = solver::bfs(test::weighted());
    auto first = session->step();
    CHECK(first.metrics.depth == 0 && first.metrics.frontier == 2);
    CHECK(session->step().metrics.depth == 1);
    CHECK(session->step().metrics.depth == 1);
}
