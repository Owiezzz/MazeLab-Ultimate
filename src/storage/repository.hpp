#pragma once
#include "experiment/runner.hpp"
#include <filesystem>

namespace mazelab {
// 文件或格式错误以异常报告；读取成功后调用方才替换当前快照。
class MapRepository {
public:
    virtual ~MapRepository() = default;
    virtual void save(const std::filesystem::path&, const MazeMap&) = 0;
    virtual MazeSnapshot load(const std::filesystem::path&) const = 0;
};
class HistoryRepository {
public:
    virtual ~HistoryRepository() = default;
    virtual void append(const ExperimentRecord&) = 0;
    virtual std::optional<ExperimentRecord> find(std::uint64_t id) const = 0;
};
}
