#pragma once
#include "experiment/batch.hpp"
#include "structures/binary_search_tree.hpp"
#include "structures/doubly_linked_list.hpp"
#include "structures/singly_linked_list.hpp"
#include <QString>

namespace mazelab {
struct Summary {
    qint64 id{}, mode{}, width{}, height{}, algorithm{}, expanded{}, steps{}, cost{}, nanos{}, peak{};
    QString file, parameters;
};
struct Group {
    MazeSnapshot map;
    std::vector<ExperimentRecord> records;
    QString parameters;
    bool manual=false;
};

class Archive {
    QString root;
    DoublyLinkedList<Summary> history;
    SinglyLinkedList<QString> maps;
    BinarySearchTree<qint64,QString> index;
    void read(QString dir);
public:
    explicit Archive(QString directory);
    void save(const std::vector<Group>& groups);
    std::vector<Summary> rows() const;
    MazeSnapshot load(qint64 id) const;
    std::vector<State> path(qint64 id) const;
};
}
