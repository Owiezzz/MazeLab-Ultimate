#include "ui/main_window.hpp"
#include "../structures/check.hpp"
#include <QApplication>
#include <QTest>
#include <QTemporaryDir>
#include <QTableWidget>
using namespace mazelab;
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    QTemporaryDir folder;
    {
        MainWindow w(folder.path());
        w.show();
        auto button=[&](const char* name){return w.findChild<QPushButton*>(name);};
        auto ready=[&]{return button("start")->isEnabled();};
        CHECK(QTest::qWaitFor(ready,5000));
        CHECK(button("nav0")->isChecked());
        button("enter2")->click();
        CHECK(QTest::qWaitFor(ready,5000));
        CHECK(button("walk")->isVisible() && button("edit")->isVisible());
        button("nav4")->click();
        button("runLab")->click();
        CHECK(QTest::qWaitFor([&]{return button("runLab")->isEnabled();},8000));
        button("nav5")->click();
        for (auto* table : w.findChildren<QTableWidget*>()) {
            if (!table->isVisible()) continue;
            CHECK(table->rowCount()==4);
            table->selectRow(0);
            table->parentWidget()->findChild<QPushButton*>("restore")->click();
        }
        CHECK(button("start")->isVisible());
        button("nav6")->click();
        w.findChild<QSpinBox*>("defaultWidth")->setValue(47);
        button("saveSettings")->click();
        button("nav0")->click();
        CHECK(button("enter0")->isVisible());
    }
    MainWindow again(folder.path());
    CHECK(again.findChild<QSpinBox*>("columns")->value()==47);
    CHECK(Archive(folder.path()+"/history").rows().size()==4);
}
