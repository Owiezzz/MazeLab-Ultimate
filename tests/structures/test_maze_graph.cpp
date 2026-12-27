#include "check.hpp"
#include "structures/maze_graph.hpp"

using namespace mazelab;

int main() {
    struct Fixture final : MazeMap {
        Mode current = Mode::Weighted;
        Cell cells[2][3]{};
        Size size() const override { return {3, 2}; }
        Mode mode() const override { return current; }
        Position start() const override { return {0, 0}; }
        Position goal() const override { return {2, 0}; }
        Cell cell(Position p) const override { return cells[p.y][p.x]; }
        Costs costs() const override { return {1, 2, 4, 9}; }
        std::uint64_t version() const override { return 1; }
    } map;
    MazeGraph graph;
    const State start{map.start(), false};
    map.cells[1][0].wall = true;
    map.cells[0][1].terrain = Terrain::Water;
    int count = 0;
    graph.forEachNeighbor(map, start, [&](Transition edge) {
        ++count;
        CHECK(edge.next.position.x == 1 && edge.next.position.y == 0);
        CHECK(edge.entryCost == 9);
        CHECK(graph.tryMove(map, edge.next, Direction::West).value().entryCost == 1);
    });
    CHECK(count == 1);
    map.current = Mode::KeyLock;
    map.cells[0][1] = {false, Terrain::Road, Feature::Key};
    map.cells[0][2].feature = Feature::Door;
    const auto key = graph.tryMove(map, start, Direction::East).value().next;
    CHECK(key.hasKey);
    CHECK(!graph.tryMove(map, {key.position, false}, Direction::East));
    CHECK(graph.tryMove(map, key, Direction::East).value().next.hasKey);
    CHECK(graph.tryMove(map, key, Direction::West).value().next.hasKey);
}
