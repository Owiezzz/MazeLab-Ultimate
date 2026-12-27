#pragma once
#include "archive.hpp"
#include "canvas.hpp"
#include "simulation/manual.hpp"
#include <QDialog>
#include <QElapsedTimer>
#include <QLabel>
#include <QSpinBox>
#include <QComboBox>

namespace mazelab {
class WalkDialog final : public QDialog {
    Exploration player;
    Canvas* view;
    QLabel* stats;
    QPushButton* undo;
    QElapsedTimer clock;
    qint64 elapsed=0;
    void refresh();
    void keyPressEvent(QKeyEvent* event) override;
public:
    WalkDialog(MazeSnapshot map,QWidget* parent);
    SearchResult resultData() const;
};

class Editor final : public QDialog {
    MazeSnapshot draft;
    Canvas* view;
    QComboBox* tool;
    QSpinBox* values[4];
    QLabel* info;
    void apply(std::optional<Position> p);
public:
    Editor(MazeSnapshot map,QWidget* parent);
    MazeSnapshot snapshot() const { return draft; }
};
}
