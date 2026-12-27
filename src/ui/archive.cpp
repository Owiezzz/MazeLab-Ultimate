#include "archive.hpp"
#include "storage/map_file.hpp"
#include <QDateTime>
#include <QDataStream>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QLockFile>
#include <QSaveFile>

namespace mazelab {
Archive::Archive(QString directory) : root(directory) {
    QDir dir(root);
    for (auto name : dir.entryList({"run-*"},QDir::Dirs,QDir::Name))
        read(dir.filePath(name));
}

void Archive::read(QString dir) {
    QFile file(dir+"/records");
    if (!file.open(QIODevice::ReadOnly)) return;
    QDataStream stream(&file);
    stream.setVersion(QDataStream::Qt_6_0);
    std::vector<Summary> batch;
    while (!stream.atEnd()) {
        Summary row;
        stream >> row.id >> row.mode >> row.width >> row.height >> row.algorithm
               >> row.expanded >> row.steps >> row.cost >> row.nanos >> row.peak
               >> row.file >> row.parameters;
        if (stream.status()!=QDataStream::Ok || row.mode<0 || row.mode>2 ||
            row.algorithm < -1 || row.algorithm>4 || QFileInfo(row.file).fileName()!=row.file) return;
        row.file=dir+"/"+row.file;
        batch.push_back(row);
    }
    QString last;
    for (auto& row : batch) {
        if (!index.insert(row.id,row.file)) continue;
        if (last!=row.file) maps.pushBack(row.file);
        last=row.file;
        history.pushBack(row);
    }
}

// 以 records 文件作为批次提交标志，读者只会看到完整写入的批次。
void Archive::save(const std::vector<Group>& groups) {
    if (!QDir().mkpath(root)) throw std::runtime_error("Cannot create archive");
    QLockFile lock(root+"/write.lock");
    if (!lock.tryLock()) throw std::runtime_error("Archive busy");
    auto id=QDateTime::currentMSecsSinceEpoch()*100;
    auto existing=QDir(root).entryList({"run-*"},QDir::Dirs,QDir::Name);
    if (!existing.empty()) id=std::max(id,existing.last().section('-',1,1).toLongLong()+100);
    const auto first=id;
    QTemporaryDir temp(root+"/run-"+QString::number(first)+"-XXXXXX");
    if (!temp.isValid()) throw std::runtime_error("Cannot create temporary directory");
    QSaveFile file(temp.filePath("records"));
    if (!file.open(QIODevice::WriteOnly)) throw std::runtime_error("Cannot write records");
    QDataStream stream(&file);
    stream.setVersion(QDataStream::Qt_6_0);
    int number=0;
    for (const auto& group : groups) {
        auto name=QString::number(++number)+".maze";
        MapFile().save(temp.filePath(name).toStdWString(),*group.map);
        auto size=group.map->size();
        for (const auto& record : group.records) {
            auto& result=record.result;
            auto& m=result.metrics;
            QFile route(temp.filePath(QString::number(id)+".path"));
            if (!route.open(QIODevice::WriteOnly)) throw std::runtime_error("Cannot save route");
            QDataStream points(&route);
            for (auto s : result.path) points << qint32(s.position.x) << qint32(s.position.y) << s.hasKey;
            if (points.status()!=QDataStream::Ok || !route.flush()) throw std::runtime_error("Route write failed");
            stream << id++ << qint64(group.map->mode()) << qint64(size.width) << qint64(size.height)
                   << (group.manual ? qint64(-1) : qint64(record.algorithm))
                   << qint64(m.expanded) << qint64(result.steps.value()) << qint64(result.totalCost.value())
                   << qint64(m.elapsed.count()) << qint64(m.peakFrontier) << name << group.parameters;
        }
    }
    if (stream.status()!=QDataStream::Ok || !file.commit()) throw std::runtime_error("Archive write failed");
    read(temp.path());
    for (auto n=first;n<id;++n)
        if (!index.find(n)) throw std::runtime_error("Archive verification failed");
    temp.setAutoRemove(false);
}

std::vector<Summary> Archive::rows() const {
    std::vector<Summary> out;
    history.forEachReverse([&](const Summary& row){out.push_back(row);});
    return out;
}

std::vector<State> Archive::path(qint64 id) const {
    auto file=index.find(id);
    if (!file) throw std::invalid_argument("Unknown record");
    QFile route(QFileInfo(*file).dir().filePath(QString::number(id)+".path"));
    if (!route.open(QIODevice::ReadOnly)) throw std::runtime_error("Route unavailable");
    QDataStream input(&route);
    std::vector<State> states;
    auto map=load(id);
    while (!input.atEnd()) {
        State s{};
        input >> s.position.x >> s.position.y >> s.hasKey;
        if (input.status()!=QDataStream::Ok || map->cell(s.position).wall)
            throw std::runtime_error("Invalid route");
        states.push_back(s);
    }
    if (states.empty()) throw std::runtime_error("Empty route");
    return states;
}

MazeSnapshot Archive::load(qint64 id) const {
    auto path=index.find(id);
    if (!path) throw std::invalid_argument("Unknown record");
    return MapFile().load(path->toStdWString());
}
}
