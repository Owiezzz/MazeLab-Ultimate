#include "generation/session.hpp"
#include "simulation/controller.hpp"
#include "storage/repository.hpp"
#include <iostream>

int main() {
    using namespace mazelab;
    for (auto mode : {Mode::Classic, Mode::KeyLock, Mode::Weighted}) {
        for (auto algorithm : {Algorithm::Bfs, Algorithm::Dfs, Algorithm::Dijkstra,
                               Algorithm::AStar, Algorithm::BidirectionalBfs}) {
            const bool expected = mode == Mode::Classic || algorithm != Algorithm::BidirectionalBfs;
            if (supports(mode, algorithm) != expected) {
                std::cerr << "Unexpected mode/algorithm compatibility\n";
                return 1;
            }
        }
    }
    const Costs costs;
    if (costs.road != 1 || costs.grass != 2 || costs.mud != 4 || costs.water != 6) {
        std::cerr << "Unexpected default entry costs\n";
        return 1;
    }
    return 0;
}
