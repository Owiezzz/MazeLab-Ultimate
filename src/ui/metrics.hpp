#pragma once
#include "solver/session.hpp"
#include <QFrame>
#include <QLabel>

namespace mazelab {
QString algorithmName(Algorithm algorithm);
class Metrics final : public QFrame {
    Algorithm kind;
    QLabel *status, *expanded, *frontier, *peak, *depth, *time, *path, *detail, *key;
public:
    explicit Metrics(Algorithm algorithm);
    void display(const SearchDelta& event, const SearchResult* result = nullptr);
    void reset(bool active);
    void setStatus(QString text);
};
}
