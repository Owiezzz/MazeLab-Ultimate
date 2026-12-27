#include "ui/tools.hpp"
#include "../solver/common.hpp"
#include <QTest>
#include <QApplication>
#include <QPushButton>
using namespace mazelab;
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    WalkDialog walk(test::locked(),nullptr);
    walk.show();
    for (auto key : {Qt::Key_Right,Qt::Key_Down,Qt::Key_Backspace,Qt::Key_Down,Qt::Key_Up,
                     Qt::Key_Right,Qt::Key_Right,Qt::Key_Right}) QTest::keyClick(&walk,key);
    CHECK(walk.resultData().steps==6 && walk.resultData().path.back().hasKey);
    Editor editor(test::weighted(),nullptr);
    editor.show();
    app.processEvents();
    auto* canvas=editor.findChild<QWidget*>("canvas");
    editor.findChild<QComboBox*>()->setCurrentIndex(3);
    QTest::mouseClick(canvas,Qt::LeftButton,{},canvas->rect().center()-QPoint(0,10));
    CHECK(editor.snapshot()->cell({2,0}).terrain==Terrain::Grass);
    editor.findChildren<QSpinBox*>()[1]->setValue(11);
    editor.findChild<QPushButton*>()->click();
    CHECK(editor.snapshot()->costs().grass==11);
}
