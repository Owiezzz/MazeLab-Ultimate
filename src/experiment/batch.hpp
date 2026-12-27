#pragma once
#include "runner.hpp"
namespace mazelab {
// 同一快照逐个运行真实会话，使用求解器自身计时，排除界面与存储。
class Batch final : public ExperimentRunner {
public:
    std::vector<ExperimentRecord> run(MazeSnapshot map,const std::vector<Algorithm>& kinds) override {
        std::vector<ExperimentRecord> records;
        for (auto kind : kinds) {
            auto session=createSearch({map,kind});
            while (session->step().status==RunState::Running) {}
            records.push_back({0,map->version(),{},kind,session->result().value()});
        }
        return records;
    }
};
}
