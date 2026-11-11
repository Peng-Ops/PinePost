#include "model.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSet>

QString operationText(const QString& op) {
    static const QMap<QString, QString> names = {
        {"create", "创建结构"}, {"insert", "插入元素"}, {"erase", "删除元素"},
        {"read", "读取元素"}, {"write", "修改数值"}, {"push", "入栈"}, {"pop", "出栈"},
        {"enqueue", "入队"}, {"dequeue", "出队"}, {"add_node", "创建节点"},
        {"remove_node", "删除节点及关联边"}, {"add_edge", "连接边"}, {"remove_edge", "删除边"},
        {"link", "连接孩子"}, {"unlink", "断开孩子"}, {"delete_subtree", "删除子树"},
        {"visit", "访问节点"}, {"watch", "观察变量"}, {"update", "更新结构"}};
    return names.value(op, op);
}
QString structureText(const QString& type) {
    static const QMap<QString, QString> names = {{"seq_list", "顺序表"}, {"linked_list", "单链表"},
        {"stack", "栈"}, {"queue", "循环队列"}, {"tree", "二叉树"}, {"graph", "图"}};
    return names.value(type, type);
}

void ReplayModel::clear() { events_.clear(); checkpoints_.clear(); checkpoints_[-1] = World{}; }
bool ReplayModel::load(const QString& path, QString* error) {
    QFile file(path);
    if (!file.exists()) { clear(); return true; }
    if (!file.open(QIODevice::ReadOnly)) { clear(); if (error) *error = file.errorString(); return false; }
    const bool oversized = file.size() > 32 * 1024 * 1024;
    const bool valid = loadBytes(file.read(32 * 1024 * 1024), error);
    if (oversized) {
        if (error) *error = "事件文件超过 32 MiB 上限；仅保留上限内的完整事件。";
        return false;
    }
    return valid;
}

bool ReplayModel::loadBytes(const QByteArray& data, QString* error) {
    clear();
    if (error) error->clear();
    World world;
    int lineNumber = 0;
    for (const auto& raw : data.split('\n')) {
        ++lineNumber;
        if (raw.trimmed().isEmpty()) continue;
        auto fail = [&](const QString& message) {
            if (error) *error = QString("事件第 %1 行：%2；保留此前完整事件。").arg(lineNumber).arg(message);
            return false;
        };
        QJsonParseError parse;
        auto document = QJsonDocument::fromJson(raw, &parse);
        if (parse.error != QJsonParseError::NoError || !document.isObject()) return fail("JSON 不完整或格式错误");
        auto e = document.object();
        if (e.value("version").toInt() != 1) return fail("不支持的协议版本");
        if (e.value("seq").toInt() != events_.size() + 1) return fail("事件序号不连续");
        if (events_.size() >= 20000) return fail("事件数量超过上限");
        const auto kind = e.value("kind").toString();
        if (kind == "structure") {
            auto state = e.value("state").toObject();
            auto id = e.value("structure").toString();
            auto type = state.value("type").toString();
            const QSet<QString> types{"seq_list", "linked_list", "stack", "queue", "tree", "graph"};
            if (id.isEmpty() || state.value("id").toString() != id || !types.contains(type)
                || !state.value("nodes").isArray() || !state.value("edges").isArray())
                return fail("结构记录缺少有效字段");
            auto nodes = state.value("nodes").toArray();
            if (nodes.size() > 128 || (!world.structures.contains(id) && world.structures.size() >= 16))
                return fail("结构或节点数量超过上限");
            QSet<QString> ids;
            for (auto value : nodes) {
                auto node = value.toObject(); auto nodeId = node.value("id").toString();
                if (nodeId.isEmpty() || ids.contains(nodeId) || !node.value("value").isDouble())
                    return fail("节点身份重复或数值无效");
                ids.insert(nodeId);
            }
            auto edges = state.value("edges").toArray();
            if (edges.size() > 16384) return fail("边数量超过上限");
            QMap<QString, QStringList> adjacency;
            QSet<QString> children;
            QSet<QString> occupiedSlots;
            for (auto value : edges) {
                auto edge = value.toObject();
                auto from = edge.value("from").toString(), to = edge.value("to").toString();
                if (!ids.contains(from) || !ids.contains(to)) return fail("边指向不存在的节点");
                if (type == "tree") {
                    auto side = edge.value("slot").toString();
                    if (children.contains(to) || occupiedSlots.contains(from + ":" + side) || (side != "left" && side != "right")) return fail("非法二叉树连接");
                    occupiedSlots.insert(from + ":" + side);
                    children.insert(to); adjacency[from].append(to);
                }
            }
            if (type == "tree") {
                // Kahn's algorithm also rejects cyclic or disconnected cyclic components.
                QMap<QString, int> degree;
                for (const auto& key : ids) degree[key] = 0;
                for (auto it = adjacency.begin(); it != adjacency.end(); ++it)
                    for (const auto& child : it.value()) ++degree[child];
                QStringList ready;
                for (auto it = degree.begin(); it != degree.end(); ++it) if (!it.value()) ready.append(it.key());
                int seen = 0;
                while (!ready.isEmpty()) {
                    auto key = ready.takeLast(); ++seen;
                    for (const auto& child : adjacency.value(key)) if (!--degree[child]) ready.append(child);
                }
                if (seen != ids.size()) return fail("二叉树包含环");
            }
        } else if (kind == "watch") {
            if (e.value("name").toString().isEmpty() || e.value("name").toString().size() > 80
                || !(e.value("value").isString() || e.value("value").isBool() || e.value("value").isDouble()))
                return fail("变量记录无效");
        } else return fail("未知事件种类");
        events_.append(e);
        apply(world, e);
        if (events_.size() % 64 == 0) checkpoints_[events_.size() - 1] = world;
    }
    return true;
}

void ReplayModel::apply(World& world, const QJsonObject& e) {
    world.event = e;
    if (e.value("kind") == "watch") world.variables[e.value("name").toString()] = e.value("value");
    else {
        auto id = e.value("structure").toString();
        world.structures[id] = e.value("state").toObject();
        QSet<QString> existing;
        for (auto n : world.structures[id].value("nodes").toArray()) existing.insert(n.toObject().value("id").toString());
        auto& visited = world.visits[id];
        visited.removeIf([&](const QString& key) { return !existing.contains(key); });
        if (e.value("op") == "visit") for (auto n : e.value("focus").toArray()) visited.append(n.toString());
    }
}

QJsonObject ReplayModel::event(int index) const {
    return index >= 0 && index < count() ? events_[index] : QJsonObject{};
}
World ReplayModel::at(int index) const {
    if (events_.isEmpty() || index < 0) return {};
    index = qMin(index, count() - 1);
    auto it = checkpoints_.upperBound(index);
    if (it == checkpoints_.begin()) return {};
    --it;
    World world = it.value();
    for (int i = it.key() + 1; i <= index; ++i) apply(world, events_[i]);
    return world;
}
