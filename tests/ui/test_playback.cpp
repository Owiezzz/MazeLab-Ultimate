#include "ui/playback.hpp"
#include "../solver/common.hpp"
#include <QApplication>
using namespace mazelab;
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    for (auto map : {test::locked(),test::weighted(),test::openMap({10,7},Mode::Classic,{9,6})}) {
        Canvas left,right;
        Metrics a(Algorithm::Bfs),b(Algorithm::Dfs);
        Playback bfs(left,a,{map,Algorithm::Bfs}), dfs(right,b,{map,Algorithm::Dfs});
        auto count = [](Metrics& card) { return card.findChild<QLabel*>("expanded")->text().toInt(); };
        for (auto* lane : {&bfs,&dfs}) {
            lane->start();
            lane->tick();
            lane->pause();
            lane->tick();
            CHECK(lane->singleStep().metrics.expanded == 2);
            lane->resume();
        }
        CHECK(count(a) == 2 && count(b) == 2);
        for (int i = 0; i < 150; ++i) {
            bfs.tick();
            dfs.tick();
        }
        CHECK(bfs.done() && dfs.done());
        CHECK(count(a) == int(test::run(solver::bfs,map).metrics.expanded));
        CHECK(count(b) == int(test::run(solver::dfs,map).metrics.expanded));
        bfs.reset();
        CHECK(bfs.singleStep().metrics.expanded == 1 && dfs.done());
    }
}
