#include "board.hpp"
#include "structures/queue.hpp"

namespace mazelab {
static Size checkedSize(Size size, Mode mode, Position start, Position goal, Costs costs) {
    if (size.width <= 0 || size.height <= 0 ||
        std::int64_t(size.width) * size.height > 1'000'000)
        throw std::invalid_argument("Map must contain 1 to 1000000 cells");
    auto inside = [size](Position p) {
        return p.x >= 0 && p.y >= 0 && p.x < size.width && p.y < size.height;
    };
    if (!inside(start) || !inside(goal)) throw std::invalid_argument("Endpoint outside map");
    if (mode < Mode::Classic || mode > Mode::Weighted) throw std::invalid_argument("Unknown mode");
    if (costs.road <= 0 || costs.grass <= 0 || costs.mud <= 0 || costs.water <= 0)
        throw std::invalid_argument("Invalid terrain cost");
    return size;
}

Board::Board(Size size, Mode mode, Position start, Position goal, Costs costs, std::uint64_t version)
    : cells_(checkedSize(size, mode, start, goal, costs)),
      mode_(mode), start_(start), goal_(goal), costs_(costs), version_(version) {
    for (int y = 0; y < size.height; ++y)
        for (int x = 0; x < size.width; ++x)
            set({x,y}, {true, Terrain::Road, Feature::None});
}

// 固定门的通行性进行连通性检查，关门时经过钥匙格也不会自动开门。
void flood(const MazeMap& map, bool unlocked, Grid<bool>& reached, Grid<Position>* parent) {
    Queue<Position> pending;
    pending.push(map.start());
    reached.at(map.start()) = true;
    while (!pending.empty()) {
        const auto p = pending.front();
        pending.pop();
        for (Position n : {Position{p.x-1,p.y}, {p.x+1,p.y}, {p.x,p.y-1}, {p.x,p.y+1}}) {
            if (!reached.contains(n) || reached.at(n)) continue;
            auto cell = map.cell(n);
            if (cell.wall || (!unlocked && cell.feature == Feature::Door)) continue;
            reached.at(n) = true;
            if (parent) parent->at(n) = p;
            pending.push(n);
        }
    }
}

void validate(const MazeMap& map) {
    auto size = map.size();
    checkedSize(size, map.mode(), map.start(), map.goal(), map.costs());
    for (auto p : {map.start(), map.goal()})
        if (map.cell(p).wall || map.cell(p).feature != Feature::None)
            throw std::invalid_argument("Endpoint must be open and unoccupied");
    Grid<bool> open(size);
    flood(map, true, open);
    int keys = 0, doors = 0;
    Position key{};
    for (int y = 0; y < size.height; ++y) {
        for (int x = 0; x < size.width; ++x) {
            Position p{x,y};
            auto cell = map.cell(p);
            if ((!cell.wall && !open.at(p)) || (cell.wall && cell.feature != Feature::None))
                throw std::invalid_argument("Isolated passage or occupied wall");
            if (cell.terrain < Terrain::Road || cell.terrain > Terrain::Water ||
                cell.feature < Feature::None || cell.feature > Feature::Door ||
                (map.mode() != Mode::Weighted && cell.terrain != Terrain::Road))
                throw std::invalid_argument("Invalid cell");
            if (cell.feature == Feature::Key) {
                ++keys;
                key = p;
            }
            if (cell.feature == Feature::Door) ++doors;
        }
    }
    if (map.mode() == Mode::KeyLock) {
        if (keys != 1 || doors != 1) throw std::invalid_argument("Expected one key and door");
        Grid<bool> closed(size);
        flood(map, false, closed);
        if (!closed.at(key) || closed.at(map.goal())) throw std::invalid_argument("Invalid lock layout");
    } else if (keys || doors) throw std::invalid_argument("Unexpected key or door");
}
}
