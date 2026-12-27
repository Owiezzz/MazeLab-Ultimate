#include "reports.hpp"
#include "metrics.hpp"
#include "canvas.hpp"
#include <QDialog>
#include "experiment/sequential.hpp"
#include "experiment/binary.hpp"
#include "experiment/bubble.hpp"
#include "experiment/quick.hpp"
#include "generation/session.hpp"
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QVBoxLayout>
#include <QDateTime>
#include <QHeaderView>
#include <QRandomGenerator>

namespace mazelab {
namespace {
const QStringList modes{"经典迷宫","钥匙与门","加权地形"};
QString dimensions(const Summary& r) { return QString("%1 × %2").arg(r.width).arg(r.height); }
QString timeOf(const Summary& r) {
    return QDateTime::fromMSecsSinceEpoch(r.id/100).toString("MM-dd HH:mm:ss");
}
struct Output { std::vector<Group> groups; QString error; };

// 尺寸组内复用一份快照；每张新地图保留随机种子和生成器。
Output measure(MazeSnapshot map,QString parameters,int pair,bool more) {
    Output out;
    try {
        std::vector<Algorithm> kinds;
        if (pair!=2) kinds={Algorithm::Bfs,Algorithm::Dfs};
        if (pair!=1) {
            kinds.push_back(Algorithm::Dijkstra);
            kinds.push_back(Algorithm::AStar);
        }
        if (!pair && map->mode()==Mode::Classic) kinds.push_back(Algorithm::BidirectionalBfs);
        out.groups.push_back({map,Batch().run(map,kinds),parameters});
        if (more) {
            auto seed=QRandomGenerator::global()->generate();
            for (Size size : {Size{21,15},{41,31},{81,61}}) {
                GenerationConfig cfg{size,map->mode(),Generator::RandomPrim,seed,6};
                cfg.costs=map->costs();
                auto generator=createGenerator(cfg);
                while (!generator->step().complete) {}
                auto generated=generator->result();
                out.groups.push_back({generated,Batch().run(generated,kinds),
                    QString("随机 Prim · 种子 %1 · 额外通道上限 6").arg(seed)});
            }
        }
    } catch (const std::exception& ex) { out.error=QString::fromUtf8(ex.what()); }
    return out;
}
}

QString summaryName(const Summary& r) {
    return r.algorithm<0 ? QString("手动探索") : algorithmName(Algorithm(r.algorithm));
}

Reports::Reports(Archive& data,bool laboratory) : archive(data),lab(laboratory) {
    auto* root=new QVBoxLayout(this);
    root->setSpacing(14);
    auto* title=new QLabel(lab ? "算法对比实验室" : "历史记录");
    title->setObjectName("brand");
    root->addWidget(title);
    if (lab) {
        auto* bar=new QHBoxLayout;
        pair=new QComboBox;
        pair->addItems({"全部适用算法","BFS 与 DFS","Dijkstra 与 A*"});
        scope=new QComboBox;
        scope->addItems({"当前地图","当前地图 + 三种尺寸"});
        run=new QPushButton("运行并保存实验");
        run->setObjectName("runLab");
        bar->addWidget(pair);
        bar->addWidget(scope);
        bar->addStretch();
        bar->addWidget(run);
        root->addLayout(bar);
        connect(run,&QPushButton::clicked,this,&Reports::execute);
        root->addWidget(new QLabel("BFS 保证步数最少，DFS 展示可行路径，Dijkstra 与 A* 保证最低成本。相同地图下可按扩展数比较搜索效率。"));
    }
    auto* controls=new QHBoxLayout;
    search=new QComboBox;
    search->addItems({"顺序查找","二分查找编号"});
    filter=new QLineEdit;
    filter->setPlaceholderText("算法、模式、尺寸或编号");
    field=new QComboBox;
    field->addItems({"编号","扩展数","步数","成本","耗时","前沿峰值"});
    order=new QComboBox;
    order->addItems({"降序","升序"});
    sort=new QComboBox;
    sort->addItems({"快速排序","冒泡排序"});
    controls->addWidget(search);
    controls->addWidget(filter,1);
    for (auto* box : {field,order,sort}) controls->addWidget(box);
    root->addLayout(controls);
    table=new QTableWidget(0,11);
    table->setHorizontalHeaderLabels({"时间","模式","尺寸","算法","扩展数","步数","成本","耗时 ms","前沿峰值","编号","地图参数"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->hide();
    table->setShowGrid(false);
    root->addWidget(table,1);
    auto* bottom=new QHBoxLayout;
    message=new QLabel;
    message->setWordWrap(true);
    bottom->addWidget(message,1);
    auto* load=new QPushButton("载入选中地图");
    auto* route=new QPushButton("查看路线");
    bottom->addWidget(route);
    connect(route,&QPushButton::clicked,this,[this] {
        if (table->currentRow()<0) return;
        try {
            auto id=table->item(table->currentRow(),9)->text().toLongLong();
            auto path=archive.path(id);
            QDialog dialog(this);
            dialog.setWindowTitle("历史路线");
            dialog.resize(800,600);
            auto* layout=new QVBoxLayout(&dialog);
            auto* canvas=new Canvas;
            layout->addWidget(canvas);
            canvas->bind(archive.load(id));
            canvas->showRoute(path);
            dialog.exec();
        } catch (const std::exception& e) { message->setText(QString::fromUtf8(e.what())); }
    });
    load->setObjectName("restore");
    bottom->addWidget(load);
    root->addLayout(bottom);
    for (auto* box : {search,field,order,sort})
        connect(box,&QComboBox::currentIndexChanged,this,&Reports::display);
    connect(filter,&QLineEdit::textChanged,this,&Reports::display);
    connect(load,&QPushButton::clicked,this,[this]{
        if (table->currentRow()<0) return;
        try { restore(archive.load(table->item(table->currentRow(),9)->text().toLongLong())); }
        catch (const std::exception& e) { message->setText(QString::fromUtf8(e.what())); }
    });
}

void Reports::refresh() {
    if (!lab) source=archive.rows();
    else if (auto map=current())
        message->setText("实验输入   "+modes[int(map->mode())]+QString("   %1 × %2   ").arg(map->size().width).arg(map->size().height)+parameters());
    display();
}

void Reports::display() {
    auto rows=source;
    auto term=filter->text().trimmed();
    if (!term.isEmpty() && search->currentIndex()) {
        quickSort(rows,[](const Summary& a,const Summary& b){return a.id<b.id;});
        auto* hit=binarySearch(rows,term.toLongLong());
        if (hit) {
            auto copy=*hit;
            rows={copy};
        } else rows.clear();
    } else if (!term.isEmpty()) {
        rows=sequentialSearch(rows,[&](const Summary& r){
            return (summaryName(r)+" "+modes[r.mode]+" "+dimensions(r)+" "+QString::number(r.id))
                .contains(term,Qt::CaseInsensitive);
        });
    }
    qint64 Summary::*keys[]={&Summary::id,&Summary::expanded,&Summary::steps,&Summary::cost,&Summary::nanos,&Summary::peak};
    auto key=keys[field->currentIndex()];
    auto less=[&](const Summary& a,const Summary& b){
        return order->currentIndex() ? a.*key<b.*key : a.*key>b.*key;
    };
    if (sort->currentIndex()) bubbleSort(rows,less);
    else quickSort(rows,less);
    table->setRowCount(0);
    table->setRowCount(int(rows.size()));
    int i=0;
    for (auto& r : rows) {
        QStringList cells{timeOf(r),modes[r.mode],dimensions(r),summaryName(r),
            r.algorithm<0 ? "—" : QString::number(r.expanded),QString::number(r.steps),QString::number(r.cost),
            QString::number(r.nanos/1e6,'f',4),r.algorithm<0 ? "—" : QString::number(r.peak),
            QString::number(r.id),r.parameters};
        for (int j=0;j<cells.size();++j) table->setItem(i,j,new QTableWidgetItem(cells[j]));
        ++i;
    }
    if (!lab) message->setText(QString("共 %1 条记录　手动探索耗时为实际用时").arg(rows.size()));
}

void Reports::execute() {
    auto input=current();
    if (!input) { message->setText("请先生成地图"); return; }
    run->setEnabled(false);
    message->setText("正在执行实验…");
    auto* watcher=new QFutureWatcher<Output>(this);
    connect(watcher,&QFutureWatcher<Output>::finished,this,[this,watcher] {
        auto out=watcher->future().takeResult();
        watcher->deleteLater();
        if (!out.error.isEmpty()) {
            message->setText(out.error);
            run->setEnabled(true);
            return;
        }
        try {
            archive.save(out.groups);
            source=archive.rows();
            std::size_t count=0;
            for (auto& g : out.groups) count+=g.records.size();
            source.resize(count);
            filter->clear();
            display();
            message->setText(QString("已保存 %1 条结果　队列、栈和开放状态的最大数量见前沿峰值").arg(count));
        } catch (const std::exception& e) { message->setText(QString::fromUtf8(e.what())); }
        run->setEnabled(true);
    });
    watcher->setFuture(QtConcurrent::run(measure,input,parameters(),pair->currentIndex(),scope->currentIndex()==1));
}
}
