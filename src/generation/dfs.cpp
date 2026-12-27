#include "base.hpp"
#include "structures/stack.hpp"

namespace mazelab::generation {
// 用显式调用栈保存递归回溯现场，避免大地图耗尽线程栈。
class DfsBacktracker final : public Base {
    Stack<Position> path;
public:
    explicit DfsBacktracker(const GenerationConfig& input) : Base(input) {
        path.push({0,0});
    }
    std::optional<Edge> nextEdge() override {
        while (!path.empty()) {
            auto current = path.top();
            auto choices = neighbors(current);
            while (!choices.empty()) {
                auto index = pick(choices.size());
                auto next = choices[index];
                if (board->cell(next).wall) {
                    path.push(next);
                    return Edge{current,next};
                }
                choices[index] = choices.back();
                choices.pop_back();
            }
            path.pop();
        }
        return std::nullopt;
    }
};
std::unique_ptr<IGeneratorSession> dfs(const GenerationConfig& config) {
    return std::make_unique<DfsBacktracker>(config);
}
}
