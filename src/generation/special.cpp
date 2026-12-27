#include "base.hpp"
#include <algorithm>

namespace mazelab::generation {
// 从起终点路径中段向两侧尝试门位。关门后只在起点侧抽取钥匙。
static void placeLock(Board& map, std::mt19937& rng, Grid<bool>& region) {
    Grid<Position> parent(map.size());
    Grid<bool> visited(map.size());
    flood(map, true, visited, &parent);
    std::vector<Position> path;
    for (auto p = map.goal(); !same(p,map.start()); p = parent.at(p))
        if (!same(p,map.goal())) path.push_back(p);
    const auto count = static_cast<int>(path.size());
    for (int i = 0; i < count; ++i) {
        const int offset = i % 2 ? -(i+1)/2 : i/2;
        auto door = path[count/2 + offset];
        map.set(door, {false,Terrain::Road,Feature::Door});
        Grid<bool> closed(map.size());
        flood(map, false, closed);
        std::vector<Position> candidates;
        if (!closed.at(map.goal())) {
            for (int y = 0; y < map.size().height; ++y)
                for (int x = 0; x < map.size().width; ++x) {
                    Position p{x,y};
                    region.at(p) = closed.at(p);
                    if (closed.at(p) && !same(p,map.start())) candidates.push_back(p);
                }
        }
        if (!candidates.empty()) {
            auto key = candidates[std::uniform_int_distribution<std::size_t>(0,candidates.size()-1)(rng)];
            map.set(key, {false,Terrain::Road,Feature::Key});
            return;
        }
        map.set(door, {});
    }
    throw std::invalid_argument("No mandatory door and reachable key fit these endpoints");
}

void Base::decorate() {
    const auto size = config.size;
    Grid<bool> region(size);
    if (config.mode == Mode::KeyLock) placeLock(*board, rng, region);
    std::vector<Position> walls;
    for (int y = 0; y < size.height; ++y)
        for (int x = 0; x < size.width; ++x) {
            Position p{x,y};
            auto cell = board->cell(p);
            if (cell.feature != Feature::None) delta_.changes.push_back({p,cell});
            if (config.extraPassages && cell.wall && (x%2 != y%2) &&
                (x%2 == 0 || x+1 < size.width) && (y%2 == 0 || y+1 < size.height))
                walls.push_back(p);
        }
    std::shuffle(walls.begin(), walls.end(), rng);
    unsigned opened = 0;
    for (auto p : walls) {
        // 禁止补开的通道把门两侧连通，包含自定义端点产生的邻接边。
        bool left = false, right = false;
        for (Position n : {Position{p.x-1,p.y},{p.x+1,p.y},{p.x,p.y-1},{p.x,p.y+1}}) {
            if (!region.contains(n) || board->cell(n).wall || board->cell(n).feature == Feature::Door) continue;
            if (region.at(n)) left = true;
            else right = true;
        }
        if (left && right) continue;
        region.at(p) = left;
        write(p, {});
        if (++opened == config.extraPassages) break;
    }
    if (config.mode == Mode::Weighted) {
        for (int y = 0; y < size.height; ++y)
            for (int x = 0; x < size.width; ++x) {
                Position p{x,y};
                if (board->cell(p).wall) continue;
                auto roll = pick(10);
                if (roll < 5) continue;
                Terrain terrain = roll < 7 ? Terrain::Grass : roll < 9 ? Terrain::Mud : Terrain::Water;
                write(p, {false,terrain,Feature::None});
            }
    }
}
}
