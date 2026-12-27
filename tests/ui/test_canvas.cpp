#include "ui/canvas.hpp"
#include "../solver/common.hpp"
#include <QApplication>
using namespace mazelab;
int main(int argc, char** argv) {
    QApplication app(argc,argv);
    Canvas canvas;
    canvas.resize(500,250);
    for (MazeSnapshot map : {test::locked(),test::weighted(),test::openMap({5,2},Mode::Classic,{4,0})}) {
        canvas.bind(map,true);
        auto blank = canvas.grab().toImage();
        canvas.bind(map);
        auto initial = canvas.grab().toImage();
        CHECK(blank != initial);
        auto session = createSearch({map,Algorithm::Bfs});
        canvas.apply(session->step());
        CHECK(canvas.grab().toImage() != initial);
        while (!session->result()) canvas.apply(session->step());
        canvas.finish(*session->result());
        CHECK(canvas.grab().toImage() != initial);
        canvas.bind(map);
        CHECK(canvas.grab().toImage() == initial);
    }
}
