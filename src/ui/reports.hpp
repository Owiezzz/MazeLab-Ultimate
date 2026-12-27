#pragma once
#include "archive.hpp"
#include <QTableWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <functional>

namespace mazelab {
class Reports final : public QWidget {
    Archive& archive;
    bool lab;
    QTableWidget* table;
    QComboBox *field,*order,*sort,*search,*pair,*scope;
    QLabel* message;
    QLineEdit* filter;
    QPushButton* run;
    std::vector<Summary> source;
    void display();
    void execute();
public:
    Reports(Archive& data,bool laboratory);
    void refresh();
    std::function<MazeSnapshot()> current;
    std::function<QString()> parameters;
    std::function<void(MazeSnapshot)> restore;
};
QString summaryName(const Summary& row);
}
