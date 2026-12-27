#pragma once
#include "playback.hpp"
#include "archive.hpp"
#include <QStackedWidget>
#include <QMainWindow>
#include <QComboBox>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>
#include <array>

namespace mazelab {
class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(QString folder = {});
private:
    std::unique_ptr<Archive> archive;
    QWidget* workspace;
    QStackedWidget* pages;
    QLabel* recent;
    std::array<QPushButton*,4> tools;
    void buildPages(QString folder);
    QWidget* settingsPage(QString file);
    void selectMode(Mode selected);
    void adopt(MazeSnapshot snapshot,QString description);
    void addTools(QVBoxLayout* layout);
    Mode mode = Mode::Classic;
    MazeSnapshot map;
    std::array<QPushButton*,3> modes;
    QComboBox *generator, *algorithm;
    QSpinBox *columns, *rows, *loops;
    QPushButton *generate, *compare, *play, *pause, *resume, *step, *reset;
    QSlider* speed;
    QLabel *heading, *status, *log, *legend, *rate;
    QVBoxLayout* cards;
    std::array<Metrics*,5> panels;
    std::array<Canvas*,2> views;
    std::array<QWidget*,2> frames;
    std::array<QLabel*,2> captions;
    std::array<std::unique_ptr<Playback>,2> lanes;
    QTimer timer;
    bool generating = false;
    std::vector<CellChange> changes;
    std::size_t nextChange = 0;
    void buildSidebar(QHBoxLayout* body);
    void buildWorkspace(QHBoxLayout* body);
    void buildControls(QVBoxLayout* root);
    void generateMap(bool animate);
    void configure();
    void sync();
    void tick();
    void updateSpeed();
    void command(void (Playback::*action)());
};
}
