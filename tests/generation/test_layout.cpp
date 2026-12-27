#include "common.hpp"
using namespace mazelab;
int main() {
    for (auto kind : {Generator::DfsBacktracker, Generator::RandomPrim, Generator::Kruskal}) {
        for (auto mode : {Mode::Classic, Mode::KeyLock, Mode::Weighted}) {
            for (unsigned seed = 0; seed < 16; ++seed) {
                GenerationConfig cfg{{22,15}, mode, kind, seed, 4, Position{2,2}, Position{20,12}};
                auto map = run(*createGenerator(cfg),cfg.size);
                CHECK(same(map->start(),*cfg.start) && same(map->goal(),*cfg.goal));
                int open = 0, varied = 0;
                for (int y = 0; y < 15; ++y)
                    for (int x = 0; x < 22; ++x) {
                        auto cell = map->cell({x,y});
                        if (!cell.wall) ++open;
                        if (cell.terrain != Terrain::Road) ++varied;
                    }
                CHECK(open == 2*11*8-1+4);
                CHECK((varied > 0) == (mode == Mode::Weighted));
            }
        }
    }
    GenerationConfig tiny{{2,1}, Mode::KeyLock, Generator::RandomPrim, 1, 0};
    expectError<std::invalid_argument>([&] { run(*createGenerator(tiny),tiny.size); });
}
