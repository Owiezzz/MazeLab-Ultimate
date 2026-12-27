#include "ui/main_window.hpp"
#include "ui/tools.hpp"
#include "ui/reports.hpp"
#include "../structures/check.hpp"
#include <QApplication>
#include <QTemporaryDir>
#include <QTest>
using namespace mazelab;
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    QTemporaryDir folder;
    MainWindow window(folder.path());
    window.show();
    auto btn=[&](QString id){return window.findChild<QPushButton*>(id);};
    auto ready=[&]{return btn("start")->isEnabled();};
    CHECK(QTest::qWaitFor(ready,5000));
    if (argc>1) window.grab().scaledToWidth(1024).save("home.png");
    btn("enter2")->click();
    CHECK(QTest::qWaitFor(ready,5000));
    Position goal{};
    QTimer::singleShot(50,[&] {
        auto* editor=dynamic_cast<Editor*>(app.activeModalWidget());
        CHECK(editor);
        auto* canvas=dynamic_cast<Canvas*>(editor->findChild<QWidget*>("canvas"));
        goal=editor->snapshot()->cell({1,0}).wall ? Position{0,1} : Position{1,0};
        editor->findChild<QComboBox*>()->setCurrentIndex(1);
        canvas->onPick(goal);
        editor->findChild<QComboBox*>()->setCurrentIndex(5);
        canvas->onPick(goal);
        editor->findChildren<QSpinBox*>()[3]->setValue(17);
        editor->findChild<QPushButton*>()->click();
    });
    btn("edit")->click();
    QTimer::singleShot(50,[&] {
        auto* walk=dynamic_cast<WalkDialog*>(app.activeModalWidget());
        CHECK(walk);
        QTest::keyClick(walk,goal.x ? Qt::Key_Right : Qt::Key_Down);
        CHECK(walk->resultData().totalCost==17);
        walk->findChildren<QPushButton*>().last()->click();
    });
    btn("walk")->click();
    btn("nav4")->click();
    btn("runLab")->click();
    CHECK(QTest::qWaitFor([&]{return btn("runLab")->isEnabled();},8000));
    CHECK(Archive(folder.path()+"/history").rows().size()==5);
    btn("nav5")->click();
    app.processEvents();
    if (argc>1) window.grab().scaledToWidth(1024).save("history.png");
    Archive archive(folder.path()+"/history");
    auto records=archive.rows();
    CHECK(records.size()==5 && records.back().algorithm==-1);
    for (auto& row : records) {
        auto map=archive.load(row.id);
        CHECK(row.cost==17 && row.steps==1 && same(map->goal(),goal));
        auto path=archive.path(row.id);
        CHECK(path.size()==2 && same(path.back().position,goal));
    }
    for (auto* table : window.findChildren<QTableWidget*>()) {
        if (!table->isVisible()) continue;
        auto* page=table->parentWidget();
        auto boxes=page->findChildren<QComboBox*>();
        boxes[3]->setCurrentIndex(1);
        boxes[2]->setCurrentIndex(1);
        CHECK(table->item(0,9)->text().toLongLong()==records.back().id);
        page->findChild<QLineEdit*>()->setText("手动探索");
        CHECK(table->rowCount()==1);
        table->selectRow(0);
        page->findChild<QPushButton*>("restore")->click();
    }
    CHECK(btn("start")->isVisible());
}
