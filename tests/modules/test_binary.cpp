#include "experiment/binary.hpp"
#include "../structures/check.hpp"
int main() {
    struct Row { int id; };
    std::vector<Row> rows{{1},{4},{8}};
    CHECK(mazelab::binarySearch(rows,8)==&rows.back());
    CHECK(!mazelab::binarySearch(rows,3));
}
