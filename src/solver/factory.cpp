#include "base.hpp"

namespace mazelab {
// 接受已构建的快照。此处不要求连通，让无解地图也能产生完整搜索事件。
std::unique_ptr<ISearchSession> createSearch(SearchRequest request) {
    auto map = std::move(request.map);
    if (!map || !supports(map->mode(),request.algorithm))
        throw std::invalid_argument("Missing map or incompatible algorithm");
    for (auto p : {map->start(),map->goal()}) {
        const auto size = map->size();
        if (p.x < 0 || p.y < 0 || p.x >= size.width || p.y >= size.height ||
            map->cell(p).wall || map->cell(p).feature != Feature::None)
            throw std::invalid_argument("Invalid search endpoint");
    }
    switch (request.algorithm) {
    case Algorithm::Bfs: return solver::bfs(std::move(map));
    case Algorithm::Dfs: return solver::dfs(std::move(map));
    case Algorithm::BidirectionalBfs: return solver::bidirectional(std::move(map));
    case Algorithm::Dijkstra: return solver::dijkstra(std::move(map));
    case Algorithm::AStar: return solver::astar(std::move(map));
    }
    throw std::invalid_argument("Unknown search algorithm");
}
}
