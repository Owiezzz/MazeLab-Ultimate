#include "metrics.hpp"
#include <QGridLayout>

namespace mazelab {
QString algorithmName(Algorithm algorithm) {
    switch (algorithm) {
    case Algorithm::Bfs: return "BFS";
    case Algorithm::Dfs: return "DFS";
    case Algorithm::BidirectionalBfs: return "双向 BFS";
    case Algorithm::Dijkstra: return "Dijkstra";
    case Algorithm::AStar: return "A*";
    }
    return {};
}

Metrics::Metrics(Algorithm algorithm) : kind(algorithm) {
    setObjectName("card");
    auto* grid = new QGridLayout(this);
    grid->setContentsMargins(14,12,14,12);
    grid->setVerticalSpacing(6);
    auto* title = new QLabel(algorithmName(kind));
    title->setObjectName("title");
    grid->addWidget(title,0,0);
    status = new QLabel;
    status->setObjectName("state");
    grid->addWidget(status,0,1,Qt::AlignRight);
    auto row = [&](QString caption, const char* name) {
        int index = grid->rowCount();
        auto* value = new QLabel;
        value->setObjectName(name);
        value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        grid->addWidget(new QLabel(caption),index,0);
        grid->addWidget(value,index,1);
        return value;
    };
    expanded = row("已扩展","expanded");
    QString queue = "队列长度";
    if (kind == Algorithm::Dfs) queue = "栈长度";
    if (kind == Algorithm::AStar) queue = "开放状态";
    if (kind == Algorithm::Dijkstra) queue = "优先队列";
    frontier = row(queue,"frontier");
    peak = row("前沿峰值","peak");
    depth = row(kind == Algorithm::Bfs ? "搜索层数" : "当前深度","depth");
    time = row("算法耗时","elapsed");
    path = row("步数 / 成本","path");
    detail = new QLabel;
    detail->setObjectName("detail");
    grid->addWidget(detail,grid->rowCount(),0,1,2);
    key = new QLabel;
    key->setObjectName("key");
    grid->addWidget(key,grid->rowCount(),0,1,2);
    reset(false);
}

void Metrics::setStatus(QString text) { status->setText(text); }

void Metrics::reset(bool active) {
    for (auto* label : {expanded,frontier,peak,depth,time,path}) label->setText("—");
    detail->hide();
    key->hide();
    setStatus(active ? "就绪" : "未运行");
}

// 仅消费本会话最后一次真实扩展；空闲及未找到路径的字段保持空值。
void Metrics::display(const SearchDelta& event, const SearchResult* result) {
    const auto& m = event.metrics;
    expanded->setText(QString::number(m.expanded));
    frontier->setText(QString::number(m.frontier));
    peak->setText(QString::number(m.peakFrontier));
    if (m.depth) depth->setText(QString::number(*m.depth));
    time->setText(QString::number(m.elapsed.count()/1e6,'f',4)+" ms");
    setStatus("运行中");
    if (kind == Algorithm::AStar) {
        detail->setText(QString("f %1    g %2    h %3").arg(*m.f).arg(*m.g).arg(*m.h));
        detail->show();
    } else if (kind == Algorithm::Dijkstra) {
        detail->setText(QString("当前最小成本   %1").arg(*m.g));
        detail->show();
    } else if (kind == Algorithm::BidirectionalBfs) {
        detail->setText(QString("正向 / 反向扩展   %1 / %2").arg(m.expanded-m.reverseExpanded).arg(m.reverseExpanded));
        detail->show();
    }
    if (event.expanded) {
        auto s = *event.expanded;
        auto text = QString("当前格   (%1, %2)").arg(s.position.x).arg(s.position.y);
        if (s.hasKey) text += "   已持钥匙";
        key->setText(text);
        key->show();
    }
    if (result) {
        setStatus(result->steps ? "已完成" : "无解");
        if (result->steps) path->setText(QString("%1 / %2").arg(*result->steps).arg(*result->totalCost));
    }
}
}
