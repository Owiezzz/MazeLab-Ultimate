#include "maze/board.hpp"
#include "../structures/check.hpp"
using namespace mazelab;
int main() {
    Board map({4,1}, Mode::KeyLock, {0,0}, {3,0}, {}, 1);
    for (int x = 0; x < 4; ++x) map.set({x,0}, {});
    map.set({1,0}, {false, Terrain::Road, Feature::Key});
    map.set({2,0}, {false, Terrain::Road, Feature::Door});
    validate(map);
    map.set({1,0}, {false, Terrain::Road, Feature::Door});
    map.set({2,0}, {false, Terrain::Road, Feature::Key});
    expectError<std::invalid_argument>([&] { validate(map); });
    Board split({3,1}, Mode::Classic, {0,0}, {2,0}, {}, 2);
    split.set({0,0}, {});
    split.set({2,0}, {});
    expectError<std::invalid_argument>([&] { validate(split); });
    expectError<std::invalid_argument>([] { Board bad({0,3}, Mode::Classic, {}, {}, {}, 0); });
}
