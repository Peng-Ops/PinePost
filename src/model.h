#pragma once
#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QStringList>
#include <QVector>

struct World {
    QMap<QString, QJsonObject> structures;
    QMap<QString, QJsonValue> variables;
    QMap<QString, QStringList> visits;
    QJsonObject event;
};

class ReplayModel {
public:
    bool load(const QString& path, QString* error);
    bool loadBytes(const QByteArray& data, QString* error);
    void clear();
    int count() const { return events_.size(); }
    QJsonObject event(int index) const;
    World at(int index) const;
private:
    QVector<QJsonObject> events_;
    QMap<int, World> checkpoints_;
    static void apply(World& world, const QJsonObject& event);
};

QString operationText(const QString& op);
QString structureText(const QString& type);
