#include "../solver/common.hpp"
#include "maze/edit.hpp"
using namespace mazelab;
int main() {
    auto map = test::weighted();
    auto copy = editMap(*map,{0,1},{3,1},{2,3,4,9},Position{1,1},Terrain::Water);
    CHECK(copy->version() != map->version() && copy->costs().water == 9);
    CHECK(map->cell({1,1}).terrain == Terrain::Road);
    CHECK(test::run(solver::bfs,copy).totalCost == 13);
    auto key = test::locked();
    expectError<std::invalid_argument>([&] { editMap(*key,{1,1},{4,0},{}); });
    expectError<std::invalid_argument>([&] { editMap(*key,{0,0},{1,0},{}); });
    expectError<std::invalid_argument>([&] { editMap(*map,{0,0},{4,0},{0,1,1,1}); });
}
