#include "check.hpp"
#include "structures/grid.hpp"

using namespace mazelab;

int main() {
    Grid<int> grid({5, 2});
    grid.at({4, 0}) = 7;
    grid.at({0, 1}) = 8;
    const auto& view = grid;
    CHECK(view.at({4, 0}) == 7 && view.at({0, 1}) == 8);
    CHECK(&view.at({4, 0}) + 1 == &view.at({0, 1}));
    expectError<std::out_of_range>([&] { grid.at({5, 0}); });
    expectError<std::out_of_range>([&] { grid.at({0, -1}); });
    expectError<std::invalid_argument>([] { Grid<int> invalid({0, 1}); });
    const int limit = std::numeric_limits<int>::max();
    expectError<std::length_error>([&] { Grid<Cost> huge({limit, limit}); });
}
