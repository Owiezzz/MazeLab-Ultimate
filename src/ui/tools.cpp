#include "tools.hpp"
#include "maze/edit.hpp"
#include <QKeyEvent>
#include <QPushButton>
#include <QVBoxLayout>
#include <QTimer>

namespace mazelab {
WalkDialog::WalkDialog(MazeSnapshot map,QWidget* parent) : QDialog(parent),player(map) {
    setWindowTitle("手动探索");
    resize(800,620);
    auto* box=new QVBoxLayout(this);
    box->addWidget(new QLabel("方向键移动　退格撤销　黄色圆环表示当前位置"));
    view=new Canvas;
    view->bind(map);
    box->addWidget(view,1);
    stats=new QLabel;
    box->addWidget(stats);
    undo=new QPushButton("撤销上一步");
    undo->setFocusPolicy(Qt::NoFocus);
    undo->setAutoDefault(false);
    box->addWidget(undo);
    connect(undo,&QPushButton::clicked,this,[this] {
        if (player.undo()) refresh();
    });
    auto* timer=new QTimer(this);
    connect(timer,&QTimer::timeout,this,[this] {
        if (!player.finished()) {
            elapsed=clock.elapsed();
            stats->setText(QString("步数 %1　成本 %2　%3 秒　%4").arg(player.steps()).arg(player.totalCost())
                .arg(elapsed/1000.,0,'f',1).arg(player.current().hasKey ? "已持钥匙" : ""));
        }
    });
    clock.start();
    timer->start(100);
    refresh();
}

void WalkDialog::refresh() {
    elapsed=clock.elapsed();
    view->showRoute(player.path());
    undo->setEnabled(player.steps() && !player.finished());
    stats->setText(QString("%1　步数 %2　成本 %3　%4 秒　%5")
        .arg(player.finished() ? "已到达终点" : "探索中").arg(player.steps()).arg(player.totalCost())
        .arg(elapsed/1000.,0,'f',2).arg(player.current().hasKey ? "已持钥匙" : ""));
    if (player.finished()) {
        auto* done=new QPushButton("保存探索记录并返回");
        layout()->addWidget(done);
        connect(done,&QPushButton::clicked,this,&QDialog::accept);
    }
}

void WalkDialog::keyPressEvent(QKeyEvent* event) {
    if (player.finished()) return QDialog::keyPressEvent(event);
    Direction dir;
    switch (event->key()) {
    case Qt::Key_Left: dir=Direction::West; break;
    case Qt::Key_Right: dir=Direction::East; break;
    case Qt::Key_Up: dir=Direction::North; break;
    case Qt::Key_Down: dir=Direction::South; break;
    case Qt::Key_Backspace: undo->click(); return;
    default: return QDialog::keyPressEvent(event);
    }
    if (player.move(dir)) refresh();
}

SearchResult WalkDialog::resultData() const {
    SearchMetrics metrics;
    metrics.elapsed=std::chrono::milliseconds(elapsed);
    return {RunState::Solved,player.path(),player.steps(),player.totalCost(),metrics};
}

Editor::Editor(MazeSnapshot map,QWidget* parent) : QDialog(parent),draft(map) {
    setWindowTitle("地图编辑");
    resize(850,650);
    auto* box=new QVBoxLayout(this);
    tool=new QComboBox;
    tool->addItems({"设置起点","设置终点"});
    box->addWidget(tool);
    if (map->mode()==Mode::Weighted) {
        auto* bar=new QHBoxLayout;
        box->addLayout(bar);
        auto c=map->costs();
        int initial[]={c.road,c.grass,c.mud,c.water};
        QStringList labels{"道路","草地","泥地","水域"};
        for (int i=0;i<4;++i) {
            tool->addItem("绘制"+labels[i]);
            bar->addWidget(new QLabel(labels[i]+"成本"));
            values[i]=new QSpinBox;
            values[i]->setRange(1,2147483647);
            values[i]->setValue(initial[i]);
            bar->addWidget(values[i]);
        }
    }
    view=new Canvas;
    view->bind(map);
    view->onPick=[this](Position p){apply(p);};
    box->addWidget(view,1);
    info=new QLabel("选择工具后单击通道。起终点须避开钥匙和门。");
    box->addWidget(info);
    auto* save=new QPushButton("应用修改");
    box->addWidget(save);
    connect(save,&QPushButton::clicked,this,[this]{apply({});});
}

void Editor::apply(std::optional<Position> p) {
    auto a=draft->start(), b=draft->goal();
    auto costs=draft->costs();
    int index=tool->currentIndex();
    if (p && index==0) a=*p;
    if (p && index==1) b=*p;
    if (draft->mode()==Mode::Weighted)
        costs={values[0]->value(),values[1]->value(),values[2]->value(),values[3]->value()};
    try {
        draft=editMap(*draft,a,b,costs,index>=2 ? p : std::nullopt,Terrain(std::max(0,index-2)));
        if (!p) return accept();
        view->bind(draft,false,true);
        info->setText(QString("已更新 (%1, %2)　点击应用修改保存").arg(p->x).arg(p->y));
    } catch (const std::exception&) {
        info->setText("此位置不可用。请选择可通行的格子，并确保钥匙可达且必须经过锁门。");
    }
}
}
