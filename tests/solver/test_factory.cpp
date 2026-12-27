#include "common.hpp"
#include "generation/session.hpp"
using namespace mazelab;

static SearchResult solve(MazeSnapshot map, Algorithm algorithm) {
    auto session = createSearch({map,algorithm});
    const int limit = 2*map->size().width*map->size().height;
    for (int i = 0; i < limit; ++i) {
        auto delta = session->step();
        if (delta.status == RunState::Running) continue;
        auto result = session->result().value();
        test::verify(*map,result);
        return result;
    }
    throw std::runtime_error("Search did not finish");
}

int main() {
    expectError<std::invalid_argument>([] { createSearch({nullptr,Algorithm::Bfs}); });
    expectError<std::invalid_argument>([] {
        createSearch({test::locked(),Algorithm::BidirectionalBfs});
    });
    auto shared = test::weighted();
    auto first = createSearch({shared,Algorithm::Bfs});
    auto other = createSearch({shared,Algorithm::Dfs});
    CHECK(first->step().metrics.expanded == 1);
    while (!other->result()) other->step();
    CHECK(!first->result() && first->step().metrics.expanded == 2);
    CHECK(other->result()->steps == 6);

    for (auto kind : {Generator::DfsBacktracker, Generator::RandomPrim, Generator::Kruskal}) {
        for (auto mode : {Mode::Classic, Mode::KeyLock, Mode::Weighted}) {
            for (unsigned seed = 0; seed < 12; ++seed) {
                auto generator = createGenerator({{22,17},mode,kind,seed,8});
                while (!generator->step().complete) {}
                auto map = generator->result();
                auto bfs = solve(map,Algorithm::Bfs);
                auto dfs = solve(map,Algorithm::Dfs);
                auto dijkstra = solve(map,Algorithm::Dijkstra);
                auto astar = solve(map,Algorithm::AStar);
                CHECK(bfs.steps <= dfs.steps && bfs.steps <= astar.steps);
                CHECK(dijkstra.totalCost == astar.totalCost);
                CHECK(dijkstra.totalCost <= bfs.totalCost && dijkstra.totalCost <= dfs.totalCost);
                if (mode != Mode::Weighted) CHECK(bfs.steps == dijkstra.steps);
                if (mode == Mode::Classic)
                    CHECK(solve(map,Algorithm::BidirectionalBfs).steps == bfs.steps);
            }
        }
    }
}
