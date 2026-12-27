#include "base.hpp"
#include <atomic>
#include <algorithm>

namespace mazelab::generation {
static std::atomic<std::uint64_t> version{1};

Base::Base(const GenerationConfig& input) : config(input), rng(input.seed) {
    auto size = config.size;
    if (size.width <= 0 || size.height <= 0) throw std::invalid_argument("Invalid size");
    board = std::make_shared<Board>(size, config.mode, config.start.value_or(Position{}),
        config.goal.value_or(Position{size.width-1,size.height-1}), config.costs, version++);
}

std::vector<Position> Base::neighbors(Position p) const {
    std::vector<Position> result;
    for (Position n : {Position{p.x-2,p.y}, {p.x+2,p.y}, {p.x,p.y-2}, {p.x,p.y+2}})
        if (n.x >= 0 && n.y >= 0 && n.x < config.size.width && n.y < config.size.height)
            result.push_back(n);
    return result;
}

std::size_t Base::pick(std::size_t count) {
    return std::uniform_int_distribution<std::size_t>(0, count-1)(rng);
}

void Base::write(Position p, Cell cell) {
    board->set(p, cell);
    delta_.changes.push_back({p,cell});
}

// 自定义端点和偶数尺寸末端沿最短局部通道接入左上方房间。
void Base::connect(Position p) {
    if (board->cell(p).wall) write(p, {});
    if (p.x % 2 && p.y % 2 && board->cell({p.x-1,p.y}).wall) write({p.x-1,p.y}, {});
}

void Base::finish() {
    connect(board->start());
    connect(board->goal());
    decorate();
    validate(*board);
    complete_ = true;
}

// 每次只打通一条生成树边，最后提交特殊布局和验证结果。
GenerationDelta Base::step() {
    if (complete_) return {{},true};
    delta_ = {};
    if (!started_) {
        write({0,0}, {});
        started_ = true;
    } else if (auto edge = nextEdge()) {
        const auto a = edge->from, b = edge->to;
        if (board->cell(a).wall) write(a, {});
        write({(a.x+b.x)/2,(a.y+b.y)/2}, {});
        if (board->cell(b).wall) write(b, {});
    } else {
        finish();
    }
    delta_.complete = complete_;
    return std::move(delta_);
}
}
