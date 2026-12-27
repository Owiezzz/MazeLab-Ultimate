#pragma once
#include "maze/map.hpp"
#include <chrono>
#include <vector>

namespace mazelab {
struct SearchRequest { MazeSnapshot map; Algorithm algorithm; };
struct SearchMetrics {
    // frontier 统计有效开放状态，过期堆副本不计入。双向搜索按方向分别计数。
    std::size_t expanded = 0, frontier = 0, peakFrontier = 0;
    std::optional<std::size_t> depth;
    std::optional<Cost> g, h, f;
    std::chrono::nanoseconds elapsed{};
    std::size_t reverseExpanded = 0, reverseFrontier = 0;
};
enum class Side { Forward, Reverse };
struct FrontierChange { State state; Side side; bool added; };
struct SearchDelta {
    RunState status;
    Side side;
    std::optional<State> expanded;
    std::vector<FrontierChange> frontierChanges;
    SearchMetrics metrics;
};
struct SearchResult {
    RunState status;
    std::vector<State> path;
    std::optional<std::size_t> steps;
    std::optional<Cost> totalCost;
    SearchMetrics metrics;
};
class ISearchSession {
public:
    virtual ~ISearchSession() = default;
    // 最多扩展一个有效状态；耗时排除调度和绘制。
    virtual SearchDelta step() = 0;
    // 搜索结束后返回结果；无解时 path 为空，步数和成本为空。
    virtual std::optional<SearchResult> result() const = 0;
};
// 会话独占算法现场，调用方提供有效且模式兼容的地图快照。
std::unique_ptr<ISearchSession> createSearch(SearchRequest);
}
