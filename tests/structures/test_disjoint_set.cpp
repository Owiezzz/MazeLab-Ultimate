#include "check.hpp"
#include "structures/disjoint_set.hpp"

using namespace mazelab;

int main() {
    DisjointSet sets(6);
    CHECK(sets.unite(0, 1));
    CHECK(sets.unite(2, 3));
    CHECK(sets.unite(1, 3));
    CHECK(!sets.unite(0, 2));
    CHECK(sets.find(0) == sets.find(3));
    CHECK(sets.find(4) != sets.find(3));
    CHECK(!sets.unite(5, 5));
    expectError<std::out_of_range>([&] { sets.find(6); });
}
