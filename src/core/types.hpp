#pragma once
#include <cstdint>

namespace mazelab {
enum class Mode { Classic, KeyLock, Weighted };
enum class Algorithm { Bfs, Dfs, BidirectionalBfs, Dijkstra, AStar };
enum class Generator { DfsBacktracker, RandomPrim, Kruskal };
enum class Terrain { Road, Grass, Mud, Water };
enum class Feature { None, Key, Door };
enum class Direction { North, East, South, West };
enum class RunState { Ready, Running, Paused, Solved, Exhausted };

struct Position { int x, y; };
struct Size { int width, height; };
struct Cell { bool wall; Terrain terrain; Feature feature; };
struct State { Position position; bool hasKey; };
struct Costs { int road = 1, grass = 2, mud = 4, water = 6; };
using Cost = std::int64_t;

// 返回指定模式是否开放此算法；双向搜索只用于经典模式。
bool supports(Mode mode, Algorithm algorithm) noexcept;
}
