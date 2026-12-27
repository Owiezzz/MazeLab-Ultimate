#include "base.hpp"
#include "structures/disjoint_set.hpp"
#include <algorithm>

namespace mazelab::generation {
// 每条无向边只收集一次，打乱后依次合并不同连通分量。
class Kruskal final : public Base {
    std::vector<Edge> edges;
    int columns;
    DisjointSet sets;
    int id(Position p) const { return p.y / 2 * columns + p.x / 2; }
public:
    explicit Kruskal(const GenerationConfig& input)
        : Base(input), columns((config.size.width + 1) / 2),
          sets(columns * ((config.size.height + 1) / 2)) {
        for (int y = 0; y < config.size.height; y += 2)
            for (int x = 0; x < config.size.width; x += 2) {
                Position p{x,y};
                for (auto n : neighbors(p))
                    if (id(p) < id(n)) edges.push_back({p,n});
            }
        std::shuffle(edges.begin(), edges.end(), rng);
    }
    std::optional<Edge> nextEdge() override {
        while (!edges.empty()) {
            auto edge = edges.back();
            edges.pop_back();
            if (sets.unite(id(edge.from), id(edge.to))) return edge;
        }
        return std::nullopt;
    }
};
std::unique_ptr<IGeneratorSession> kruskal(const GenerationConfig& config) {
    return std::make_unique<Kruskal>(config);
}
}

namespace mazelab {
std::unique_ptr<IGeneratorSession> createGenerator(const GenerationConfig& config) {
    switch (config.generator) {
    case Generator::DfsBacktracker: return generation::dfs(config);
    case Generator::RandomPrim: return generation::prim(config);
    case Generator::Kruskal: return generation::kruskal(config);
    }
    throw std::invalid_argument("Unknown generator");
}
}
