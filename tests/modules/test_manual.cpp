#include "../solver/common.hpp"
#include "simulation/manual.hpp"
using namespace mazelab;
int main() {
    Exploration player(test::locked());
    CHECK(!player.undo() && !player.move(Direction::West) && !player.move(Direction::South));
    CHECK(player.move(Direction::East) && !player.move(Direction::East));
    CHECK(player.move(Direction::South) && player.current().hasKey);
    CHECK(player.undo() && !player.current().hasKey);
    CHECK(player.move(Direction::South) && player.move(Direction::North));
    for (int i = 0; i < 3; ++i) CHECK(player.move(Direction::East));
    CHECK(player.finished() && player.steps() == 6 && player.path().size() == 7);
    Exploration water(test::weighted());
    CHECK(water.move(Direction::East) && water.totalCost() == 6);
    CHECK(water.undo() && water.totalCost() == 0);
}
