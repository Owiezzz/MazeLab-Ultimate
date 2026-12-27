#include "ui/reports.hpp"
#include "../solver/common.hpp"
#include <QApplication>
#include <QTest>
#include <QTemporaryDir>
using namespace mazelab;
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    QTemporaryDir dir;
    Archive archive(dir.path());
    Reports lab(archive,true);
    lab.current=[] {return test::weighted();};
    lab.parameters=[] {return QString("test");};
    lab.findChildren<QComboBox*>()[1]->setCurrentIndex(1);
    auto* run=lab.findChild<QPushButton*>("runLab");
    run->click();
    CHECK(QTest::qWaitFor([&]{return run->isEnabled();},10000));
    CHECK(archive.rows().size()==16);
    Reports history(archive,false);
    history.refresh();
    auto* table=history.findChild<QTableWidget*>();
    CHECK(table->rowCount()==16);
    auto id=table->item(4,9)->text();
    auto* filter=history.findChild<QLineEdit*>();
    filter->setText("Dijkstra");
    CHECK(table->rowCount()==4);
    history.findChildren<QComboBox*>().first()->setCurrentIndex(1);
    filter->setText(id);
    CHECK(table->rowCount()==1 && table->item(0,9)->text()==id);
}
