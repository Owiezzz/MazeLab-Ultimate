#include "ui/main_window.hpp"
#include <QApplication>
#include <QElapsedTimer>
#include <QTimer>
#include <QWindow>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    mazelab::MainWindow window;
    window.show();

    // 用正常窗口和事件循环检查原生窗口是否已经暴露，再自动退出。
    QTimer probe;
    QElapsedTimer elapsed;
    if (app.arguments().contains(QStringLiteral("--smoke-test"))) {
        elapsed.start();
        QObject::connect(&probe, &QTimer::timeout, &app, [&] {
            if (window.isVisible() && window.windowHandle() && window.windowHandle()->isExposed()) {
                app.exit(0);
            } else if (elapsed.elapsed() >= 8000) {
                app.exit(1);
            }
        });
        probe.start(50);
    }
    return app.exec();
}
