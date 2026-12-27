#include "common.hpp"
#include "storage/map_file.hpp"
#include <fstream>
using namespace mazelab;
int main() {
    MapFile repository;
    const std::filesystem::path file = "roundtrip-test.maze";
    CHECK(!std::filesystem::exists(file));
    for (auto generator : {Generator::DfsBacktracker, Generator::RandomPrim, Generator::Kruskal}) {
        for (auto mode : {Mode::Classic, Mode::KeyLock, Mode::Weighted}) {
            GenerationConfig cfg{{14,11},mode,generator,44,2,Position{2,2},Position{12,10},{3,5,7,11}};
            auto original = run(*createGenerator(cfg),cfg.size);
            repository.save(file,*original);
            Board invalid({1,1},Mode::Classic,{},{},{},0);
            expectError<std::invalid_argument>([&] { repository.save(file,invalid); });
            auto copy = repository.load(file);
            CHECK(copy->mode() == mode && copy->version() == original->version());
            CHECK(copy->size().width == 14 && copy->size().height == 11);
            CHECK(same(copy->start(),*cfg.start) && same(copy->goal(),*cfg.goal));
            auto c = copy->costs();
            CHECK(c.road == 3 && c.grass == 5 && c.mud == 7 && c.water == 11);
            for (int y = 0; y < 11; ++y)
                for (int x = 0; x < 14; ++x) {
                    auto a = original->cell({x,y}), b = copy->cell({x,y});
                    CHECK(a.wall == b.wall && a.terrain == b.terrain && a.feature == b.feature);
                }
        }
    }
    for (auto bad : {"MAZELAB 2", "MAZELAB 1 1 0 1000000 3 0 0 1 0 1 2 4 6",
                     "MAZELAB 1 1 0 3 1 0 0 2 0 1 2 4 6 000100000",
                     "MAZELAB 1 1 0 1 1 0 0 0 0 1 2 4 6 090",
                     "MAZELAB 1 1 0 1 1 0 0 0 0 1 2 4 6 000 junk",
                     "MAZELAB 1 1 0 1 1 0 0 0 0 1 2 4 6 00"}) {
        std::ofstream(file) << bad;
        expectError<std::invalid_argument>([&] { repository.load(file); });
    }
    CHECK(std::filesystem::remove(file));
    expectError<std::runtime_error>([&] { repository.load(file); });
}
