#include "main_window.hpp"
#include "reports.hpp"
#include "tools.hpp"
#include "storage/map_file.hpp"
#include <QButtonGroup>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QSettings>
#include <QFormLayout>
#include <QMessageBox>
#include <QStandardPaths>

namespace mazelab {
namespace {
QLabel* title(QString text) {
    auto* label=new QLabel(text);
    label->setObjectName("brand");
    return label;
}
const QStringList labels{"项目首页","经典迷宫","钥匙与门","加权地形","算法对比实验室","历史记录","设置"};
}

void MainWindow::buildPages(QString folder) {
    if (folder.isEmpty()) folder=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    archive=std::make_unique<Archive>(folder+"/history");
    auto* outer=new QWidget;
    auto* layout=new QHBoxLayout(outer);
    auto* nav=new QVBoxLayout;
    nav->setSpacing(10);
    nav->addWidget(title("MazeLab"));
    nav->addSpacing(16);
    layout->addLayout(nav);
    pages=new QStackedWidget;
    layout->addWidget(pages,1);
    workspace=takeCentralWidget();
    setCentralWidget(outer);
    pages->addWidget(workspace);
    auto* home=new QWidget;
    auto* homeBox=new QVBoxLayout(home);
    homeBox->setContentsMargins(28,24,28,24);
    homeBox->setSpacing(18);
    homeBox->addWidget(title("MazeLab Ultimate"));
    homeBox->addWidget(new QLabel("生成迷宫，手动探索路线，或在同一张地图上比较五种寻路算法。"));
    auto* cards=new QHBoxLayout;
    cards->setSpacing(16);
    homeBox->addLayout(cards,1);
    for (int i=0;i<3;++i) {
        auto* card=new QFrame;
        card->setObjectName("card");
        auto* column=new QVBoxLayout(card);
        auto* preview=new Canvas;
        auto session=createGenerator({{19,13},Mode(i),Generator(i),42,3});
        while (!session->step().complete) {}
        preview->bind(session->result());
        column->addWidget(preview,1);
        auto* enter=new QPushButton(labels[i+1]+"    →");
        enter->setObjectName("enter"+QString::number(i));
        column->addWidget(enter);
        connect(enter,&QPushButton::clicked,modes[i],&QPushButton::click);
        cards->addWidget(card,1);
    }
    homeBox->addWidget(title("最近实验与探索"));
    recent=new QLabel;
    recent->setMinimumHeight(112);
    homeBox->addWidget(recent);
    pages->addWidget(home);
    auto* lab=new Reports(*archive,true);
    auto* history=new Reports(*archive,false);
    for (auto* report : {lab,history}) {
        pages->addWidget(report);
        report->current=[this]{return map;};
        report->parameters=[this]{return log->property("mapInfo").toString();};
        report->restore=[this](MazeSnapshot original){adopt(original,"历史地图");};
    }
    pages->addWidget(settingsPage(folder+"/settings.ini"));
    auto* group=new QButtonGroup(this);
    for (int i=0;i<labels.size();++i) {
        QPushButton* b;
        if (i>=1 && i<=3) b=modes[i-1];
        else {
            b=new QPushButton(labels[i]);
            b->setObjectName("nav"+QString::number(i));
        }
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedWidth(148);
        b->setCheckable(true);
        group->addButton(b,i);
        nav->addWidget(b);
    }
    nav->addStretch();
    connect(group,&QButtonGroup::idClicked,this,[=](int id) {
        if (id>=1 && id<=3) {
            pages->setCurrentWidget(workspace);
            if (mode!=Mode(id-1) || (!map && !generating)) {
                selectMode(Mode(id-1));
                generateMap(false);
            }
            return;
        }
        if (pause->isEnabled()) pause->click();
        if (id==0) {
            QStringList lines;
            for (auto& r : archive->rows()) {
                lines << QString("%1      %2    %3 × %4      %5      %6 步      成本 %7")
                    .arg(QDateTime::fromMSecsSinceEpoch(r.id/100).toString("MM-dd HH:mm"))
                    .arg(labels[r.mode+1]).arg(r.width).arg(r.height).arg(summaryName(r)).arg(r.steps).arg(r.cost);
                if (lines.size()==5) break;
            }
            recent->setText(lines.empty() ? "在实验室运行实验或完成手动探索后，记录会显示在这里。" : lines.join("\n"));
            pages->setCurrentWidget(home);
        } else {
            pages->setCurrentIndex(id-2);
            if (id==4) lab->refresh();
            if (id==5) history->refresh();
        }
    });
    group->button(0)->click();
}

QWidget* MainWindow::settingsPage(QString file) {
    auto* page=new QWidget;
    auto* layout=new QVBoxLayout(page);
    layout->setContentsMargins(30,30,30,30);
    layout->addWidget(title("设置"));
    auto* form=new QFormLayout;
    form->setVerticalSpacing(18);
    layout->addLayout(form);
    auto* settings=new QSettings(file,QSettings::IniFormat,page);
    auto spin=[&](QString name,QString caption,int maximum,int fallback) {
        auto* input=new QSpinBox;
        input->setObjectName(name);
        input->setRange(5,maximum);
        input->setValue(settings->value(name,fallback).toInt());
        form->addRow(caption,input);
        return input;
    };
    auto* width=spin("defaultWidth","默认宽度",301,31);
    auto* height=spin("defaultHeight","默认高度",301,23);
    auto* method=new QComboBox;
    auto* rate=new QComboBox;
    for (int i=0;i<3;++i) method->addItem(generator->itemText(i));
    for (int n : {1,2,5,10,20,40,80,160,320,640}) rate->addItem(QString("%1 步/秒").arg(n));
    method->setCurrentIndex(qBound(0,settings->value("method",0).toInt(),2));
    rate->setCurrentIndex(qBound(0,settings->value("rate",4).toInt(),9));
    form->addRow("生成算法",method);
    form->addRow("搜索速度",rate);
    auto apply=[=] {
        columns->setValue(width->value());
        rows->setValue(height->value());
        generator->setCurrentIndex(method->currentIndex());
        speed->setValue(rate->currentIndex());
    };
    apply();
    auto* save=new QPushButton("保存设置");
    save->setObjectName("saveSettings");
    layout->addWidget(save);
    auto* feedback=new QLabel("地图参数在下次生成时生效。");
    layout->addWidget(feedback);
    layout->addStretch();
    connect(save,&QPushButton::clicked,this,[=] {
        settings->setValue("defaultWidth",width->value());
        settings->setValue("defaultHeight",height->value());
        settings->setValue("method",method->currentIndex());
        settings->setValue("rate",rate->currentIndex());
        settings->sync();
        apply();
        feedback->setText(settings->status()==QSettings::NoError ? "已保存，地图参数在下次生成时生效。" : "无法写入设置文件");
    });
    return page;
}

void MainWindow::selectMode(Mode selected) {
    mode=selected;
    modes[int(mode)]->setChecked(true);
    QSignalBlocker block(algorithm);
    int index=algorithm->findData(int(Algorithm::BidirectionalBfs));
    if (mode==Mode::Classic && index<0) algorithm->addItem("双向 BFS",int(Algorithm::BidirectionalBfs));
    if (mode!=Mode::Classic && index>=0) algorithm->removeItem(index);
}

void MainWindow::adopt(MazeSnapshot snapshot,QString description) {
    map=std::move(snapshot);
    selectMode(map->mode());
    heading->setText(QString("%1    /    %2 × %3").arg(labels[int(mode)+1]).arg(map->size().width).arg(map->size().height));
    log->setProperty("mapInfo",description);
    pages->setCurrentWidget(workspace);
    configure();
}

void MainWindow::addTools(QVBoxLayout* layout) {
    auto* walk=new QPushButton("手动探索");
    walk->setObjectName("walk");
    auto* edit=new QPushButton("端点与地形编辑");
    edit->setObjectName("edit");
    auto* save=new QPushButton("保存");
    auto* open=new QPushButton("读取");
    tools={walk,edit,save,open};
    layout->addWidget(walk);
    layout->addWidget(edit);
    auto* row=new QHBoxLayout;
    row->addWidget(save);
    row->addWidget(open);
    layout->addLayout(row);
    for (auto* b : tools) connect(b,&QPushButton::clicked,this,[this,b,walk,edit,save] {
        if (pause->isEnabled()) pause->click();
        try {
            if (b==walk) {
                WalkDialog dialog(map,this);
                if (dialog.exec()==QDialog::Accepted) {
                    ExperimentRecord record{0,map->version(),{},Algorithm::Bfs,dialog.resultData()};
                    archive->save({{map,{record},log->property("mapInfo").toString(),true}});
                    log->setText("探索记录已保存");
                }
            } else if (b==edit) {
                Editor dialog(map,this);
                if (dialog.exec()==QDialog::Accepted) adopt(dialog.snapshot(),log->property("mapInfo").toString()+" · 已编辑");
            } else if (b==save) {
                auto path=QFileDialog::getSaveFileName(this,"保存地图","maze.maze","MazeLab (*.maze)");
                if (!path.isEmpty()) MapFile().save(path.toStdWString(),*map);
            } else {
                auto path=QFileDialog::getOpenFileName(this,"读取地图",{},"MazeLab (*.maze)");
                if (!path.isEmpty()) adopt(MapFile().load(path.toStdWString()),QFileInfo(path).fileName());
            }
        } catch (const std::exception& e) {
            QMessageBox::warning(this,"操作失败",QString::fromUtf8(e.what()));
        }
    });
}
}
