#include "optimal.hpp"
using namespace mazelab;
int main() {
    test::optimal(solver::dijkstra);
    auto session = solver::dijkstra(test::weighted());
    Cost previous = 0;
    while (!session->result()) {
        auto stats = session->step().metrics;
        CHECK(stats.g.value() >= previous && !stats.h && !stats.f);
        previous = *stats.g;
    }
    CHECK(previous == 6);
}
