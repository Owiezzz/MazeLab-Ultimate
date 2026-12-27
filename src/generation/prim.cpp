#include "base.hpp"

namespace mazelab::generation {
// 边界表只从已接入的房间向外扩展。随机抽边后用尾项补位。
class RandomPrim final : public Base {
    std::vector<Edge> frontier;
    void expand(Position p) {
        for (auto n : neighbors(p))
            if (board->cell(n).wall) frontier.push_back({p,n});
    }
public:
    explicit RandomPrim(const GenerationConfig& input) : Base(input) { expand({0,0}); }
    std::optional<Edge> nextEdge() override {
        while (!frontier.empty()) {
            auto index = pick(frontier.size());
            auto edge = frontier[index];
            frontier[index] = frontier.back();
            frontier.pop_back();
            if (!board->cell(edge.to).wall) continue;
            expand(edge.to);
            return edge;
        }
        return std::nullopt;
    }
};
std::unique_ptr<IGeneratorSession> prim(const GenerationConfig& config) {
    return std::make_unique<RandomPrim>(config);
}
}
