#pragma once
#include "solver/session.hpp"

namespace mazelab {
class SimulationController {
public:
    virtual ~SimulationController() = default;
    virtual RunState status() const = 0;
    virtual void start() = 0;
    virtual void pause() = 0;
    virtual void resume() = 0;
    // 在就绪或暂停时接受单步，返回真实搜索事件。
    virtual SearchDelta singleStep() = 0;
    // 在绑定的地图版本上清空现场，回到就绪状态。
    virtual void reset() = 0;
};
class ManualSession {
public:
    virtual ~ManualSession() = default;
    virtual State current() const = 0;
    virtual bool move(Direction) = 0;
    virtual bool undo() = 0;
    virtual std::size_t steps() const = 0;
    virtual Cost totalCost() const = 0;
};
}
