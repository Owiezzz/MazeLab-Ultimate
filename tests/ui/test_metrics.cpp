#include "ui/metrics.hpp"
#include "../solver/common.hpp"
#include <QApplication>
using namespace mazelab;
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    for (auto kind : {Algorithm::Bfs,Algorithm::Dfs,Algorithm::AStar,Algorithm::Dijkstra,Algorithm::BidirectionalBfs}) {
        Metrics panel(kind);
        auto field = [&](const char* name) { return panel.findChild<QLabel*>(name)->text(); };
        auto map = kind == Algorithm::BidirectionalBfs ? test::openMap({6,3},Mode::Classic,{5,2}) : test::weighted();
        auto session = createSearch({map,kind});
        do {
            auto e = session->step();
            auto result = session->result();
            panel.display(e,result ? &*result : nullptr);
            CHECK(field("expanded").toULongLong() == e.metrics.expanded);
            CHECK(field("frontier").toULongLong() == e.metrics.frontier);
            CHECK(field("peak").toULongLong() == e.metrics.peakFrontier);
            CHECK(field("depth").toULongLong() == *e.metrics.depth);
            CHECK(field("elapsed") == QString::number(e.metrics.elapsed.count()/1e6,'f',4)+" ms");
            if (kind == Algorithm::AStar)
                CHECK(field("detail") == QString("f %1    g %2    h %3").arg(*e.metrics.f).arg(*e.metrics.g).arg(*e.metrics.h));
            if (result) CHECK(field("path") == QString("%1 / %2").arg(*result->steps).arg(*result->totalCost));
            else CHECK(field("path") == "—");
        } while (!session->result());
        panel.reset(true);
        CHECK(field("expanded") == "—");
    }
}
