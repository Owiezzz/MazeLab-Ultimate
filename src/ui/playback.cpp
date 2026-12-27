#include "playback.hpp"

namespace mazelab {
Playback::Playback(Canvas& view, Metrics& card, SearchRequest input)
    : canvas(view), panel(card), request(std::move(input)) { reset(); }

void Playback::reset() {
    session = createSearch(request);
    state = RunState::Ready;
    canvas.bind(request.map);
    panel.reset(true);
}

void Playback::start() {
    if (state == RunState::Ready) {
        state = RunState::Running;
        panel.setStatus("运行中");
    }
}
void Playback::pause() {
    if (state == RunState::Running) {
        state = RunState::Paused;
        panel.setStatus("已暂停");
    }
}
void Playback::resume() {
    if (state == RunState::Paused) {
        state = RunState::Running;
        panel.setStatus("运行中");
    }
}

SearchDelta Playback::advance() {
    auto event = session->step();
    canvas.apply(event);
    if (event.status == RunState::Solved || event.status == RunState::Exhausted) {
        state = event.status;
        auto result = session->result();
        canvas.finish(*result);
        panel.display(event,&*result);
    } else {
        panel.display(event);
        if (state == RunState::Paused) panel.setStatus("已暂停");
    }
    event.status = state;
    return event;
}

SearchDelta Playback::singleStep() {
    if (state == RunState::Running || done()) throw std::logic_error("Single step unavailable");
    state = RunState::Paused;
    return advance();
}
void Playback::tick() {
    if (state == RunState::Running) advance();
}
}
