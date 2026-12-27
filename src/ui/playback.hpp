#pragma once
#include "canvas.hpp"
#include "metrics.hpp"
#include "simulation/controller.hpp"

namespace mazelab {
// 每个画布独占搜索会话，调度器对两个实例发送同一控制命令。
class Playback final : public SimulationController {
    Canvas& canvas;
    Metrics& panel;
    SearchRequest request;
    std::unique_ptr<ISearchSession> session;
    RunState state = RunState::Ready;
    SearchDelta advance();
public:
    Playback(Canvas& view, Metrics& card, SearchRequest input);
    RunState status() const override { return state; }
    void start() override;
    void pause() override;
    void resume() override;
    SearchDelta singleStep() override;
    void reset() override;
    void tick();
    bool done() const { return state == RunState::Solved || state == RunState::Exhausted; }
};
}
