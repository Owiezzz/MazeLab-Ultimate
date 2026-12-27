#pragma once
#include "session.hpp"
#include "maze/board.hpp"
#include "structures/maze_graph.hpp"

namespace mazelab::solver {
struct Record {
    State parent{};
    Cost cost = -1; // 正权图中 -1 表示尚未发现。
    std::size_t depth = 0;
    bool closed = false;
};

// 钥匙模式单独为持钥状态分配一层。双向搜索的反向侧另建一份表。
class Records {
    Grid<Record> plain;
    std::unique_ptr<Grid<Record>> keyed;
public:
    explicit Records(const MazeMap& map) : plain(map.size()) {
        if (map.mode() == Mode::KeyLock) keyed = std::make_unique<Grid<Record>>(map.size());
    }
    Record& operator[](State state) {
        if (state.hasKey && !keyed) throw std::invalid_argument("Key outside key-lock mode");
        return state.hasKey ? keyed->at(state.position) : plain.at(state.position);
    }
};

class Base : public ISearchSession {
    std::optional<SearchResult> final_;
    virtual void advance() = 0;
protected:
    MazeSnapshot map;
    MazeGraph graph;
    Records records;
    SearchDelta event{};
    State start;
    explicit Base(MazeSnapshot input);
    void added(State state, Side side = Side::Forward);
    void expand(State state, Record& record, Side side = Side::Forward);
    void solve(State meeting, Records* reverse = nullptr);
    // BFS、DFS 首次发现即记父链。返回是否需要把该状态放入前沿。
    bool discover(State parent, Transition edge);
public:
    SearchDelta step() final;
    std::optional<SearchResult> result() const final { return final_; }
};
using Session = std::unique_ptr<ISearchSession>;
Session bfs(MazeSnapshot);
Session dfs(MazeSnapshot);
Session bidirectional(MazeSnapshot);
Session dijkstra(MazeSnapshot);
Session astar(MazeSnapshot);
}
