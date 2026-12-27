#pragma once
#include "generation/session.hpp"
#include "solver/session.hpp"
#include <QImage>
#include <QWidget>
#include <functional>

namespace mazelab {
class Canvas final : public QWidget {
    MazeSnapshot map;
    QImage cells;
    QImage terrainMarks;
    std::vector<unsigned char> waiting;
    std::optional<Position> current, key, door;
    double zoom = 1;
    QPointF offset, last;
    QRectF area() const;
    void constrain();
    void paintEvent(QPaintEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    QPointF press;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseDoubleClickEvent(QMouseEvent*) override;
public:
    explicit Canvas(QWidget* parent = nullptr);
    void bind(MazeSnapshot snapshot, bool blank = false, bool keepView = false);
    std::function<void(Position)> onPick;
    void showRoute(const std::vector<State>& path);
    void setCell(CellChange change);
    void apply(const SearchDelta& delta);
    void finish(const SearchResult& result);
    void fit();
};
}
