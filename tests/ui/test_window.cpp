#include "ui/main_window.hpp"
#include "../structures/check.hpp"
#include <QApplication>
#include <QTest>
#include <iostream>
#include <QTemporaryDir>
using namespace mazelab;

int main(int argc,char** argv) {
    QApplication app(argc,argv);
    QTemporaryDir folder;
    MainWindow window(folder.path());
    window.show();
    CHECK(QTest::qWaitForWindowExposed(&window));
    auto btn = [&](const char* name) { return window.findChild<QPushButton*>(name); };
    auto click = [&](const char* name) {
        CHECK(btn(name)->isEnabled());
        QTest::mouseClick(btn(name),Qt::LeftButton);
    };
    auto ready = [&] { return btn("start")->isEnabled(); };
    auto count = [&](int id) {
        for (auto* card : window.findChildren<QFrame*>("card"))
            if (card->property("algorithm").isValid() && card->property("algorithm").toInt() == id)
                return card->findChild<QLabel*>("expanded")->text().toInt();
        return -1;
    };
    CHECK(QTest::qWaitFor(ready,5000));
    click("enter0");
    auto* speed = window.findChild<QSlider*>("speed");
    auto modes = window.findChildren<QPushButton*>("mode");
    auto* choice = window.findChild<QComboBox*>("algorithm");
    CHECK(modes.size() == 3);
    for (int i = 0; i < 3; ++i) {
        if (i) QTest::mouseClick(modes[i],Qt::LeftButton);
        CHECK(QTest::qWaitFor(ready,5000));
        CHECK(choice->count() == (i == 0 ? 5 : 4));
        click("compare");
        CHECK(window.findChild<QWidget*>("right")->isVisible());
        speed->setValue(0);
        click("start");
        QTest::qWait(80);
        CHECK(count(0) == 0 && count(1) == 0);
        speed->setValue(5);
        CHECK(QTest::qWaitFor([&] { return count(0) >= 3; },3000));
        click("pause");
        int before = count(0);
        QTest::qWait(100);
        CHECK(count(0) == before && count(1) == before);
        click("step");
        CHECK(count(0) == before+1 && count(1) == before+1);
        speed->setValue(9);
        click("resume");
        CHECK(QTest::qWaitFor([&] { return !btn("pause")->isEnabled(); },5000));
        CHECK(count(0) > before && count(1) > before);
        if (i == 1 && argc > 1) window.grab().save("dual.png");
        click("reset");
        CHECK(ready() && count(0) == 0 && count(1) == 0);
        click("compare");
        for (int j = 0; j < choice->count(); ++j) {
            choice->setCurrentIndex(j);
            click("step");
            CHECK(count(choice->currentData().toInt()) == 1);
            click("reset");
        }
    }
    speed->setValue(6);
    click("start");
    QTest::qWait(180);
    click("pause");
    if (argc > 1) window.grab().save("single.png");
    click("reset");
    speed->setValue(9);
    window.resize(1024,700);
    window.findChild<QSpinBox*>("columns")->setValue(301);
    window.findChild<QSpinBox*>("rows")->setValue(301);
    QTimer heart;
    QElapsedTimer gap;
    qint64 worst = 0;
    int beats = 0;
    QObject::connect(&heart,&QTimer::timeout,[&] {
        worst = std::max(worst,gap.restart());
        ++beats;
    });
    gap.start();
    heart.start(16);
    click("generate");
    CHECK(!ready());
    CHECK(QTest::qWaitFor(ready,15000));
    click("compare");
    click("start");
    QTest::qWait(800);
    click("pause");
    heart.stop();
    std::cout << "301x301, heartbeat count " << beats << ", worst interval " << worst
              << " ms, expanded " << count(0) << " / " << count(1) << std::endl;
    CHECK(beats > 30 && worst < 500 && count(0) > 0 && count(1) > 0);
}
