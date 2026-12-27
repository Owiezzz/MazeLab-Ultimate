#include "canvas.hpp"
#include <QPainter>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace mazelab {
static constexpr QRgb wall = 0xff192431;
static constexpr QRgb terrain[] = {0xffb8c7d6,0xff649979,0xffa37c59,0xff447cbc};

Canvas::Canvas(QWidget* parent) : QWidget(parent) {
    setObjectName("canvas");
    setMinimumSize(100,120);
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    setToolTip("滚轮缩放 · 拖动平移 · 双击适应窗口");
}

void Canvas::bind(MazeSnapshot snapshot, bool blank, bool keepView) {
    map = std::move(snapshot);
    auto size = map->size();
    cells = QImage(size.width,size.height,QImage::Format_RGB32);
    cells.fill(wall);
    terrainMarks = {};
    if (map->mode() == Mode::Weighted) {
        terrainMarks = QImage(size.width*4,size.height*4,QImage::Format_ARGB32_Premultiplied);
        terrainMarks.fill(Qt::transparent);
    }
    waiting.assign(size.width*size.height,0);
    current.reset();
    key.reset();
    door.reset();
    if (!blank)
        for (int y = 0; y < size.height; ++y)
            for (int x = 0; x < size.width; ++x) setCell({{x,y},map->cell({x,y})});
    if (keepView) update();
    else fit();
}

void Canvas::setCell(CellChange change) {
    auto p = change.position;
    auto c = change.value;
    cells.setPixel(p.x,p.y,c.wall ? wall : terrain[int(c.terrain)]);
    // 保留右下角地形色块，搜索覆盖后仍可追溯每格的进入成本。
    if (!terrainMarks.isNull() && !c.wall && c.terrain != Terrain::Road) {
        terrainMarks.setPixel(4*p.x+3,4*p.y+3,terrain[int(c.terrain)]);
        terrainMarks.setPixel(4*p.x+2,4*p.y+3,terrain[int(c.terrain)]);
    }
    if (c.feature == Feature::Key) key = p;
    if (c.feature == Feature::Door) door = p;
}

// 同一坐标可能在两个方向或不同持钥层同时等待，按计数合成画面。
void Canvas::apply(const SearchDelta& delta) {
    for (auto change : delta.frontierChanges) {
        auto p = change.state.position;
        auto& count = waiting[p.y*cells.width()+p.x];
        if (change.added) ++count;
        else --count;
        cells.setPixel(p.x,p.y,count ? 0xffad91f7 :
            (change.side == Side::Forward ? 0xff3776a5 : 0xff5361ad));
    }
    if (delta.expanded) current = delta.expanded->position;
    update();
}

void Canvas::finish(const SearchResult& result) {
    current.reset();
    for (auto state : result.path)
        cells.setPixel(state.position.x,state.position.y,0xff43e0bd);
    update();
}

QRectF Canvas::area() const {
    double scale = std::min(double(width()-16)/cells.width(),double(height()-16)/cells.height())*zoom;
    QSizeF size = QSizeF(cells.size())*scale;
    return QRectF(QPointF((width()-size.width())/2,(height()-size.height())/2)+offset,size);
}

void Canvas::paintEvent(QPaintEvent*) {
    if (!map) return;
    QPainter painter(this);
    auto rect = area();
    painter.drawImage(rect,cells);
    auto unit = rect.width()/cells.width();
    if (!terrainMarks.isNull() && unit >= 6) painter.drawImage(rect,terrainMarks);
    auto mark = [&](Position p, QColor color, QString text) {
        auto center = rect.topLeft()+QPointF(p.x+.5,p.y+.5)*unit;
        auto radius = std::max(2.,unit*.46);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawEllipse(center,radius,radius);
        if (unit >= 8) {
            auto font = painter.font();
            font.setBold(true);
            font.setPixelSize(std::max(7,int(unit*.67)));
            painter.setFont(font);
            painter.setPen(QColor("#101721"));
            painter.drawText(QRectF(center-QPointF(radius,radius),QSizeF(2*radius,2*radius)),Qt::AlignCenter,text);
        }
    };
    painter.setRenderHint(QPainter::Antialiasing);
    if (key) mark(*key,QColor("#f5d757"),"K");
    if (door) mark(*door,QColor("#e9a567"),"D");
    mark(map->start(),QColor("#6bef99"),"S");
    mark(map->goal(),QColor("#ff8496"),"E");
    if (current) {
        auto p = *current;
        auto center = rect.topLeft()+QPointF(p.x+.5,p.y+.5)*unit;
        painter.setPen(QPen(QColor("#ffd462"),std::max(2.,unit*.16)));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(center,unit*.45,unit*.45);
    }
}

void Canvas::fit() {
    zoom = 1;
    offset = {};
    update();
}
void Canvas::constrain() {
    auto rect = area();
    double dx = std::max(0.,(rect.width()-width()+16)/2);
    double dy = std::max(0.,(rect.height()-height()+16)/2);
    offset = {std::clamp(offset.x(),-dx,dx),std::clamp(offset.y(),-dy,dy)};
    update();
}
void Canvas::wheelEvent(QWheelEvent* event) {
    if (!map) return;
    double old = zoom;
    zoom = std::clamp(old*std::pow(1.2,event->angleDelta().y()/120.),1.,32.);
    offset += (event->position()-area().center())*(1-zoom/old);
    constrain();
}
void Canvas::mousePressEvent(QMouseEvent* event) { press = last = event->position(); }
void Canvas::mouseReleaseEvent(QMouseEvent* event) {
    if (!map || !onPick || event->button()!=Qt::LeftButton ||
        (press-event->position()).manhattanLength()>4) return;
    auto p=event->position()-area().topLeft();
    auto unit=area().width()/cells.width();
    if (p.x()>=0 && p.y()>=0 && p.x()<area().width() && p.y()<area().height())
        onPick({int(p.x()/unit),int(p.y()/unit)});
}
void Canvas::showRoute(const std::vector<State>& path) {
    bind(map,false,true);
    for (auto s : path) cells.setPixel(s.position.x,s.position.y,0xff43e0bd);
    current=path.back().position;
}
void Canvas::mouseMoveEvent(QMouseEvent* event) {
    if (!map) return;
    offset += event->position()-last;
    last = event->position();
    constrain();
}
void Canvas::mouseDoubleClickEvent(QMouseEvent*) { fit(); }
}
