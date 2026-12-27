#include "ui/archive.hpp"
#include "../solver/common.hpp"
#include <QTemporaryDir>
using namespace mazelab;
int main() {
    QTemporaryDir dir;
    auto map=test::weighted();
    auto records=Batch().run(map,{Algorithm::Bfs,Algorithm::Dijkstra,Algorithm::AStar});
    CHECK(records[0].result.totalCost==19 && records[1].result.totalCost==6);
    Archive archive(dir.path());
    archive.save({{map,records,"weighted"}});
    Archive restored(dir.path());
    auto rows=restored.rows();
    CHECK(rows.size()==3 && rows[0].cost==6 && rows[2].steps==4);
    auto copy=restored.load(rows[0].id);
    CHECK(copy->cell({1,0}).terrain==Terrain::Water);
    expectError<std::invalid_argument>([&]{restored.load(0);});
}
