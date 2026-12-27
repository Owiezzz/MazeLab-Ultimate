#pragma once
#include "solver/session.hpp"
#include <string>

namespace mazelab {
struct ExperimentRecord {
    std::uint64_t id, mapVersion;
    std::string mapId;
    Algorithm algorithm;
    SearchResult result;
};
class ExperimentRunner {
public:
    virtual ~ExperimentRunner() = default;
    // 所有算法绑定同一快照；结果按请求顺序返回。
    virtual std::vector<ExperimentRecord> run(MazeSnapshot,
        const std::vector<Algorithm>& algorithms) = 0;
};
}
