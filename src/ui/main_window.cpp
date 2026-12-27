#include "main_window.hpp"
#include <QButtonGroup>
#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QRandomGenerator>
#include <QScrollArea>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>

namespace mazelab {
namespace {
const QStringList names{"经典迷宫","钥匙与门","加权地形"};
const int rates[] = {1,2,5,10,20,40,80,160,320,640};
struct Generated {
    MazeSnapshot map;
    std::vector<CellChange> changes;
    QString error;
};

// 工作线程只接触配置和核心会话，返回已验证快照及实际开路顺序。
Generated generateBoard(GenerationConfig config, bool animate) {
    Generated output;
    try {
        auto session = createGenerator(config);
        for (;;) {
            auto delta = session->step();
            if (animate)
                output.changes.insert(output.changes.end(),delta.changes.begin(),delta.changes.end());
            if (delta.complete) break;
        }
        output.map = session->result();
    } catch (const std::exception& error) {
        output.error = QString::fromUtf8(error.what());
    }
    return output;
}

QPushButton* button(QString text, const char* id) {
    auto* b = new QPushButton(text);
    b->setObjectName(id);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}
QLabel* label(QString text, const char* id) {
    auto* l = new QLabel(text);
    l->setObjectName(id);
    return l;
}
}

MainWindow::MainWindow(QString folder) {
    setWindowTitle("MazeLab Ultimate");
    resize(1220,780);
    auto* page = new QWidget;
    setCentralWidget(page);
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(18,14,18,10);
    root->setSpacing(12);
    auto* header = new QHBoxLayout;
    header->addWidget(label("MazeLab <span style='color:#56dbc1'>Ultimate</span>","brand"));
    header->addSpacing(22);
    heading = label("","heading");
    header->addWidget(heading);
    header->addStretch();
    status = label("","status");
    header->addWidget(status);
    root->addLayout(header);
    auto* body = new QHBoxLayout;
    body->setSpacing(12);
    root->addLayout(body,1);
    buildSidebar(body);
    buildWorkspace(body);
    buildControls(root);
    buildPages(folder);
    setStyleSheet(R"(
        QWidget { background:#0e151f; color:#dfe9f2; font:14px "Microsoft YaHei UI"; }
        QFrame#card, QFrame#sidebar {background:#151f2c;border:1px solid #29394b;border-radius:12px;}
        QLabel {background:transparent;color:#aabdd1;}
        QLabel#brand {font: bold 23px "Segoe UI";color:#f4f7fa;}
        QLabel#title {font-size:16px;font-weight:bold;color:#edf5fc;}
        QLabel#state,QLabel#status,QLabel#detail {color:#62ddc8;}
        QLabel#status {background:#16332f;padding:5px 14px;border-radius:10px;}
        QLabel#heading,QLabel#expanded,QLabel#frontier,QLabel#depth,QLabel#peak,
        QLabel#path,QLabel#elapsed {color:#f2f6ff;}
        QLabel#key,QLabel#legend,QLabel#log {font-size:12px;}
        QPushButton,QComboBox,QSpinBox {background:#202f41;border:1px solid #344659;
            border-radius:7px;padding:6px 10px;min-height:19px;}
        QSpinBox {padding:5px 3px;}
        QLineEdit {background:#202f41;border:1px solid #344659;border-radius:6px;padding:7px;}
        QHeaderView::section {background:#203044;color:#b6d1e8;padding:7px;border:none;}
        QTableWidget {border:1px solid #29394b;selection-background-color:#235c57;}
        QPushButton:hover,QComboBox:hover {background:#2a4055;border-color:#648497;}
        QPushButton:disabled,QComboBox:disabled {color:#708195;background:#17212d;border-color:#243242;}
        QPushButton:checked {background:#173e3d;color:#6aefd3;border-color:#398d82;}
        QPushButton#start:enabled,QPushButton#resume:enabled {background:#5ae1c4;color:#0a2d2a;font-weight:bold;}
        QPushButton#mode {text-align:left;padding-left:14px;}
        QComboBox QAbstractItemView {background:#192737;selection-background-color:#266962;}
        QScrollArea {border:none;}
        QScrollBar:vertical {background:#101925;width:8px;}
        QScrollBar::handle:vertical {background:#42566d;border-radius:4px;min-height:20px;}
        QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical {height:0;}
        QSlider::groove:horizontal {height:5px;background:#2d4054;border-radius:2px;}
        QSlider::sub-page:horizontal {background:#56dbc1;border-radius:2px;}
        QSlider::handle:horizontal {background:#a4f8e6;width:14px;margin:-5px 0;border-radius:7px;}
    )");
    timer.setTimerType(Qt::PreciseTimer);
    connect(&timer,&QTimer::timeout,this,&MainWindow::tick);
    updateSpeed();
    generateMap(false);
}

void MainWindow::buildSidebar(QHBoxLayout* body) {
    auto* box = new QFrame;
    box->setObjectName("sidebar");
    box->setFixedWidth(192);
    auto* layout = new QVBoxLayout(box);
    layout->setContentsMargins(14,16,14,16);
    layout->setSpacing(8);
    body->addWidget(box);
    for (int i = 0; i < 3; ++i) {
        modes[i] = button(names[i],"mode");
    }
    layout->addSpacing(10);
    layout->addWidget(label("地图生成","title"));
    generator = new QComboBox;
    generator->setObjectName("generator");
    generator->addItems({"DFS 回溯","随机 Prim","Kruskal"});
    layout->addWidget(generator);
    layout->addWidget(new QLabel("宽度 × 高度"));
    auto* dimensions = new QHBoxLayout;
    columns = new QSpinBox;
    rows = new QSpinBox;
    for (auto* spin : {columns,rows}) {
        spin->setRange(5,301);
        dimensions->addWidget(spin);
    }
    columns->setObjectName("columns");
    rows->setObjectName("rows");
    columns->setValue(31);
    rows->setValue(23);
    layout->addLayout(dimensions);
    loops = new QSpinBox;
    loops->setRange(0,25000);
    loops->setValue(6);
    loops->setPrefix("额外通道   ");
    layout->addWidget(loops);
    generate = button("重新生成","generate");
    layout->addWidget(generate);
    layout->addSpacing(10);
    layout->addWidget(label("寻路算法","title"));
    algorithm = new QComboBox;
    algorithm->setObjectName("algorithm");
    for (auto kind : {Algorithm::Bfs,Algorithm::Dfs,Algorithm::Dijkstra,Algorithm::AStar,Algorithm::BidirectionalBfs})
        algorithm->addItem(algorithmName(kind),int(kind));
    layout->addWidget(algorithm);
    compare = button("BFS / DFS 双图对比","compare");
    compare->setCheckable(true);
    layout->addWidget(compare);
    addTools(layout);
    layout->addStretch();
    connect(generate,&QPushButton::clicked,this,[this] { generateMap(true); });
    connect(compare,&QPushButton::toggled,this,&MainWindow::configure);
    connect(algorithm,&QComboBox::currentIndexChanged,this,&MainWindow::configure);
}

void MainWindow::buildWorkspace(QHBoxLayout* body) {
    auto* center = new QVBoxLayout;
    auto* maps = new QHBoxLayout;
    body->addLayout(center,1);
    center->addLayout(maps,1);
    for (int i = 0; i < 2; ++i) {
        frames[i] = new QFrame;
        frames[i]->setObjectName("card");
        auto* layout = new QVBoxLayout(frames[i]);
        captions[i] = label("","title");
        views[i] = new Canvas;
        views[i]->setObjectName(i ? "right" : "left");
        layout->addWidget(captions[i]);
        layout->addWidget(views[i],1);
        maps->addWidget(frames[i],1);
    }
    frames[1]->hide();
    legend = label("","legend");
    legend->setAlignment(Qt::AlignCenter);
    legend->setWordWrap(true);
    center->addWidget(legend);
    auto* side = new QVBoxLayout;
    body->addLayout(side);
    side->addWidget(label("实时数据","title"));
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFixedWidth(252);
    auto* content = new QWidget;
    cards = new QVBoxLayout(content);
    cards->setContentsMargins(0,0,2,0);
    cards->setSpacing(10);
    for (int i = 0; i < 5; ++i) {
        panels[i] = new Metrics(Algorithm(i));
        panels[i]->setProperty("algorithm",i);
        cards->addWidget(panels[i]);
        if (i > 1) panels[i]->hide();
    }
    cards->addStretch();
    scroll->setWidget(content);
    side->addWidget(scroll,1);
}

void MainWindow::buildControls(QVBoxLayout* root) {
    auto* bar = new QHBoxLayout;
    play = button("开始","start");
    pause = button("暂停","pause");
    resume = button("继续","resume");
    step = button("单步","step");
    reset = button("重置","reset");
    for (auto* b : {play,pause,resume,step,reset}) {
        b->setMinimumWidth(62);
        bar->addWidget(b);
    }
    bar->addStretch();
    bar->addWidget(new QLabel("动画速度"));
    speed = new QSlider(Qt::Horizontal);
    speed->setObjectName("speed");
    speed->setRange(0,9);
    speed->setValue(4);
    speed->setMinimumWidth(110);
    speed->setMaximumWidth(200);
    bar->addWidget(speed,1);
    rate = label("","rate");
    rate->setMinimumWidth(75);
    bar->addWidget(rate);
    root->addLayout(bar);
    log = label("","log");
    log->setWordWrap(true);
    root->addWidget(log);
    connect(speed,&QSlider::valueChanged,this,&MainWindow::updateSpeed);
    connect(play,&QPushButton::clicked,this,[this] { command(&Playback::start); });
    connect(pause,&QPushButton::clicked,this,[this] { command(&Playback::pause); });
    connect(resume,&QPushButton::clicked,this,[this] { command(&Playback::resume); });
    connect(reset,&QPushButton::clicked,this,&MainWindow::configure);
    connect(step,&QPushButton::clicked,this,[this] {
        for (auto& lane : lanes) if (lane && !lane->done()) lane->singleStep();
        sync();
    });
}

void MainWindow::generateMap(bool animate) {
    timer.stop();
    generating = true;
    lanes = {};
    for (auto* panel : panels) panel->reset(false);
    sync();
    GenerationConfig config{{columns->value(),rows->value()},mode,Generator(generator->currentIndex()),
        QRandomGenerator::global()->generate(),unsigned(loops->value())};
    heading->setText(QString("%1    /    %2 × %3").arg(names[int(mode)]).arg(config.size.width).arg(config.size.height));
    log->setProperty("mapInfo",generator->currentText()+QString(" · 种子 %1 · 额外通道上限 %2").arg(config.seed).arg(config.extraPassages));
    log->setText(log->property("mapInfo").toString());
    auto* watcher = new QFutureWatcher<Generated>(this);
    connect(watcher,&QFutureWatcher<Generated>::finished,this,[this,watcher] {
        auto output = watcher->future().takeResult();
        watcher->deleteLater();
        if (!output.map) {
            generating = false;
            map.reset();
            sync();
            log->setText("生成失败，请重新生成   "+output.error);
            return;
        }
        map = std::move(output.map);
        changes = std::move(output.changes);
        nextChange = 0;
        if (changes.empty()) configure();
        else {
            for (int i = 0; i < 2; ++i) {
                if (frames[i]->isHidden()) continue;
                views[i]->bind(map,true);
                captions[i]->setText("正在生成   /   "+generator->currentText());
            }
            timer.start(16);
        }
    });
    watcher->setFuture(QtConcurrent::run(generateBoard,config,animate));
}

void MainWindow::configure() {
    if (!map) return;
    timer.stop();
    generating = false;
    lanes = {};
    bool dual = compare->isChecked();
    frames[1]->setVisible(dual);
    auto selected = Algorithm(algorithm->currentData().toInt());
    for (int i = 0; i < 5; ++i) {
        panels[i]->reset(false);
        panels[i]->setVisible(i < 2 || (!dual && i == int(selected)));
    }
    cards->insertWidget(0,panels[0]);
    cards->insertWidget(1,panels[1]);
    if (!dual) cards->insertWidget(0,panels[int(selected)]);
    for (int i = 0; i < (dual ? 2 : 1); ++i) {
        Algorithm kind = dual ? Algorithm(i) : selected;
        QString description;
        switch (kind) {
        case Algorithm::Bfs: description = "广度优先"; break;
        case Algorithm::Dfs: description = "深度优先"; break;
        case Algorithm::BidirectionalBfs: description = "双向搜索"; break;
        default: description = "最低成本"; break;
        }
        captions[i]->setText(algorithmName(kind)+"    /    "+description);
        lanes[i] = std::make_unique<Playback>(*views[i],*panels[int(kind)],SearchRequest{map,kind});
    }
    QString symbols = "<font color='#6bef99'>● S 起点</font>　<font color='#ff8496'>● E 终点</font>　"
        "<font color='#ffd462'>◉ 当前</font>　<font color='#74b5eb'>■ 已扩展</font>　"
        "<font color='#ad91f7'>■ 待搜索</font>　<font color='#43e0bd'>■ 路径</font>";
    if (mode == Mode::KeyLock) symbols += "<br><font color='#f5d757'>K 钥匙</font>　<font color='#e9a567'>D 锁门</font>";
    if (mode == Mode::Weighted) {
        auto c = map->costs();
        symbols += QString("<br>道路 %1　<font color='#83ba95'>草地 %2</font>　"
            "<font color='#ce9f74'>泥地 %3</font>　<font color='#77acf2'>水域 %4</font>")
            .arg(c.road).arg(c.grass).arg(c.mud).arg(c.water);
    }
    legend->setText(symbols);
    updateSpeed();
    sync();
}

void MainWindow::command(void (Playback::*action)()) {
    for (auto& lane : lanes) if (lane) (lane.get()->*action)();
    sync();
}

void MainWindow::sync() {
    bool ready = !generating && lanes[0] && lanes[0]->status() == RunState::Ready;
    bool running = false, paused = false;
    for (auto& lane : lanes) {
        if (!lane) continue;
        running |= lane->status() == RunState::Running;
        paused |= lane->status() == RunState::Paused;
    }
    for (auto* b : modes) b->setEnabled(!generating);
    for (auto* b : tools) b->setEnabled(!generating && bool(map));
    for (int id : {4,5}) findChild<QPushButton*>("nav"+QString::number(id))->setEnabled(!generating);
    for (auto* spin : {columns,rows,loops}) spin->setEnabled(!generating);
    generator->setEnabled(!generating);
    generate->setEnabled(!generating);
    compare->setEnabled(!generating && bool(map));
    algorithm->setEnabled(compare->isEnabled() && !compare->isChecked());
    play->setEnabled(ready);
    pause->setEnabled(running);
    resume->setEnabled(paused);
    step->setEnabled(ready || paused);
    reset->setEnabled(!generating && bool(map));
    QString text = "已完成";
    if (generating) text = "生成中";
    else if (!map) text = "生成失败";
    else if (running) text = "搜索中";
    else if (paused) text = "已暂停";
    else if (ready) text = "就绪";
    else if (lanes[0]->status() == RunState::Exhausted) text = "无解";
    status->setText(text);
    if (map && !generating) {
        auto action = compare->isChecked() ? QString("BFS / DFS") : algorithm->currentText();
        log->setText(log->property("mapInfo").toString()+"    ·    "+action+" "+text);
    }
    if (running) timer.start();
    else timer.stop();
}

void MainWindow::updateSpeed() {
    int hz = rates[speed->value()];
    rate->setText(QString("%1 步/秒").arg(hz));
    if (!generating) timer.setInterval(hz <= 40 ? 1000/hz : 25);
}

// 同一计时器推进两侧。每次回调限制计算时间，给绘制和输入留出机会。
void MainWindow::tick() {
    if (generating) {
        auto batch = std::max<std::size_t>(1,changes.size()/100);
        auto end = std::min(changes.size(),nextChange+batch);
        while (nextChange < end) {
            for (auto* view : views)
                if (view->isVisible()) view->setCell(changes[nextChange]);
            ++nextChange;
        }
        for (auto* view : views) view->update();
        if (nextChange == changes.size()) {
            changes.clear();
            configure();
        }
        return;
    }
    QElapsedTimer budget;
    budget.start();
    int steps = std::max(1,rates[speed->value()]/40);
    for (int i = 0; i < steps && budget.elapsed() < 7; ++i) {
        for (auto& lane : lanes) if (lane) lane->tick();
        if (lanes[0]->done() && (!lanes[1] || lanes[1]->done())) {
            sync();
            break;
        }
    }
}
}
