#include "canvas.h"
#include <QGraphicsItem>
#include <QJsonArray>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <functional>

namespace {
constexpr qreal Pi = 3.14159265358979323846;
QColor teal("#087f8c"), ink("#193545"), muted("#647985");
QGraphicsTextItem* text(QGraphicsScene& scene, const QString& value, QPointF point, int size,
                         QColor color = ink, bool bold = false) {
    auto* item = scene.addText(value, QFont("Microsoft YaHei UI", size, bold ? QFont::DemiBold : QFont::Normal));
    item->setDefaultTextColor(color); item->setPos(point); return item;
}
}

Canvas::Canvas(QWidget* parent) : QGraphicsView(parent) {
    setScene(&scene_); setRenderHint(QPainter::Antialiasing); setBackgroundBrush(QColor("#f2f6f8"));
    setDragMode(ScrollHandDrag); setTransformationAnchor(AnchorUnderMouse);
    setFrameShape(QFrame::NoFrame);
    connect(&animation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) { render(value.toReal()); });
    showWorld({}, false);
}

Canvas::Layout Canvas::layout(const World& world) {
    Layout result;
    auto keys = world.structures.keys();
    std::sort(keys.begin(), keys.end(), [](const auto& a, const auto& b) { return a.mid(1).toInt() < b.mid(1).toInt(); });
    qreal y = 20;
    QString selected = world.event.value("structure").toString();
    QSet<QString> focused;
    for (auto f : world.event.value("focus").toArray()) focused.insert(f.toString());
    for (const auto& key : keys) {
        auto state = world.structures[key]; auto type = state.value("type").toString();
        auto nodes = state.value("nodes").toArray(); auto edges = state.value("edges").toArray();
        Card card;
        card.title = state.value("name").toString() + "  ·  " + structureText(type) + "  /  " + key;
        card.subtitle = QString("size = %1").arg(nodes.size());
        if (type == "seq_list") card.subtitle += QString("    capacity = %1    插入/删除移动由索引位置决定").arg(state.value("capacity").toInt());
        if (type == "linked_list") card.subtitle += "    HEAD → 首节点    尾节点 → null";
        if (type == "stack") card.subtitle += "    LIFO · 顶部是最后压入的元素";
        if (type == "queue") card.subtitle += QString("    head = %1    tail = %2    capacity = %3    size 区分空与满")
            .arg(state.value("head").toInt()).arg(state.value("tail").toInt()).arg(state.value("capacity").toInt());
        if (type == "graph") card.subtitle += state.value("directed").toBool() ? "    有向图" : "    无向图";
        if (type == "tree") card.subtitle += "    L / R 为左右孩子；未连接节点按独立根展示";
        QMap<QString, QPointF> positions;
        qreal width = 750, height = 200;
        if (type == "tree") {
            QMap<QString, QMap<QString, QString>> children;
            QSet<QString> hasParent;
            for (auto value : edges) {
                auto e = value.toObject(); children[e.value("from").toString()][e.value("slot").toString()] = e.value("to").toString();
                hasParent.insert(e.value("to").toString());
            }
            int column = 0, maxDepth = 0;
            std::function<void(QString, int)> walk = [&](QString node, int depth) {
                if (node.isEmpty()) return;
                maxDepth = qMax(maxDepth, depth);
                walk(children.value(node).value("left"), depth + 1);
                positions[node] = QPointF(64 + column++ * 82, 116 + depth * 86);
                walk(children.value(node).value("right"), depth + 1);
            };
            for (auto value : nodes) { auto id = value.toObject().value("id").toString(); if (!hasParent.contains(id)) walk(id, 0); }
            width = qMax<qreal>(750, column * 82 + 80); height = qMax<qreal>(230, maxDepth * 86 + 185);
        } else if (type == "graph") {
            qreal radius = qMax<qreal>(120, nodes.size() * 12);
            width = qMax<qreal>(750, radius * 2 + 160); height = radius * 2 + 180;
            for (int i = 0; i < nodes.size(); ++i) {
                qreal angle = -Pi / 2 + 2 * Pi * i / qMax(1, int(nodes.size()));
                positions[nodes[i].toObject().value("id").toString()] =
                    QPointF(width / 2 + radius * std::cos(angle), 110 + radius + radius * std::sin(angle));
            }
        } else if (type == "stack") {
            height = qMax<qreal>(220, nodes.size() * 60 + 120);
            for (int i = 0; i < nodes.size(); ++i)
                positions[nodes[i].toObject().value("id").toString()] = QPointF(140, height - 62 - i * 60);
        } else {
            const int columns = type == "linked_list" ? 6 : 8;
            int capacity = type == "queue" || type == "seq_list" ? state.value("capacity").toInt(1) : nodes.size();
            capacity = qBound(0, capacity, 128);
            height = qMax<qreal>(200, 115 + ((qMax(1, capacity) - 1) / columns + 1) * 78);
            for (int i = 0; i < capacity; ++i) {
                QPointF pos(65 + i % columns * (type == "linked_list" ? 110 : 84), 112 + i / columns * 78);
                card.emptySlots.append(pos);
                QString label = QString::number(i);
                if (type == "queue") {
                    if (i == state.value("head").toInt()) label += " H";
                    if (i == state.value("tail").toInt()) label += " T";
                }
                card.slotLabels.append(label);
            }
            for (int i = 0; i < nodes.size(); ++i) {
                auto n = nodes[i].toObject(); int slot = type == "queue" ? n.value("slot").toInt() : i;
                positions[n.value("id").toString()] = QPointF(65 + slot % columns * (type == "linked_list" ? 110 : 84), 112 + slot / columns * 78);
            }
        }
        card.bounds = QRectF(20, y, width, height);
        if (!world.visits.value(key).isEmpty()) {
            card.subtitle += "\n访问记录：" + world.visits.value(key).join(" → ");
            // Keep long traversal histories in the inspector; don't enlarge a card indefinitely.
            if (card.subtitle.size() > 160) card.subtitle = card.subtitle.left(157) + "…";
        }
        for (auto& point : card.emptySlots) point += card.bounds.topLeft();
        result.cards.append(card);
        for (auto value : nodes) {
            auto node = value.toObject(); auto id = node.value("id").toString();
            QString label = id;
            if (type == "stack" && value == nodes.last()) label += " · TOP";
            result.nodes[key + ":" + id] = {positions.value(id) + card.bounds.topLeft(), QString::number(node.value("value").toInt()),
                label, key, key == selected && focused.contains(id), world.visits.value(key).contains(id)};
        }
        for (auto value : edges) {
            auto edge = value.toObject(); auto slot = edge.value("slot").toString();
            result.edges.append({key + ":" + edge.value("from").toString(), key + ":" + edge.value("to").toString(),
                slot == "left" ? "L" : slot == "right" ? "R" : "", type != "graph" || state.value("directed").toBool()});
        }
        y += height + 24;
        result.bounds = result.bounds.united(card.bounds);
    }
    if (result.cards.isEmpty()) result.bounds = QRectF(0, 0, 800, 450);
    result.bounds.adjust(-15, -15, 30, 30);
    return result;
}

void Canvas::showWorld(const World& world, bool animate, int duration) {
    animation_.stop(); previous_ = current_; current_ = layout(world);
    scene_.setSceneRect(current_.bounds.united(previous_.bounds));
    if (animate && !previous_.cards.isEmpty()) {
        animation_.setDuration(qMax(40, duration)); animation_.setStartValue(0.0); animation_.setEndValue(1.0);
        animation_.setEasingCurve(QEasingCurve::InOutCubic); animation_.start();
    } else render(1);
}

void Canvas::render(qreal progress) {
    scene_.clear();
    if (current_.cards.isEmpty()) {
        text(scene_, "让代码中的结构变化，看得见。", {48, 90}, 24, ink, true);
        text(scene_, "选择示例，运行 Python 或 C++，再逐步查看每一次操作。\n\n拖动画布平移 · 滚轮缩放 · 可保存当前结构图", {48, 155}, 12, muted);
        return;
    }
    for (const auto& card : current_.cards) {
        auto* box = scene_.addRect(card.bounds, QPen(QColor("#dce6eb")), QBrush(Qt::white));
        box->setZValue(-5);
        text(scene_, card.title, card.bounds.topLeft() + QPointF(20, 12), 13, ink, true);
        text(scene_, card.subtitle, card.bounds.topLeft() + QPointF(20, 42), 9, muted);
        for (int i = 0; i < card.emptySlots.size(); ++i) {
            auto point = card.emptySlots[i];
            scene_.addRect(QRectF(point - QPointF(28, 21), QSizeF(56, 42)), QPen(QColor("#d9e5e9"), 1, Qt::DashLine), QBrush(QColor("#f8fafb")));
            text(scene_, card.slotLabels[i], point + QPointF(-17, 25), 8, muted);
        }
    }
    QMap<QString, QPointF> positions;
    for (auto it = current_.nodes.begin(); it != current_.nodes.end(); ++it) {
        QPointF end = it->position;
        QPointF start = previous_.nodes.contains(it.key()) ? previous_.nodes[it.key()].position : end - QPointF(0, 36);
        positions[it.key()] = start * (1 - progress) + end * progress;
    }
    auto drawEdge = [&](const Edge& edge, bool removed) {
        auto point = [&](const QString& key) { return positions.contains(key) ? positions[key] : previous_.nodes.value(key).position; };
        QPointF a = point(edge.from), b = point(edge.to);
        QLineF line(a, b); if (line.length() < 1) return;
        QPointF direction = (b - a) / line.length(); a += direction * 29; b -= direction * 29;
        QPainterPath path(a);
        bool reverse = false;
        for (const auto& other : current_.edges) if (other.from == edge.to && other.to == edge.from) reverse = true;
        if (reverse) path.quadTo((a + b) / 2 + QPointF(-direction.y(), direction.x()) * 30, b);
        else path.lineTo(b);
        QColor color = removed ? QColor("#d48585") : QColor("#7f9ca6");
        auto* item = scene_.addPath(path, QPen(color, 2, removed ? Qt::DashLine : Qt::SolidLine));
        if (removed) item->setOpacity(1 - progress);
        if (edge.directed) {
            QPointF before = path.pointAtPercent(.94), end = path.pointAtPercent(1);
            qreal angle = std::atan2(end.y() - before.y(), end.x() - before.x());
            QPolygonF arrow; arrow << end << end - QPointF(std::cos(angle - .5), std::sin(angle - .5)) * 11
                << end - QPointF(std::cos(angle + .5), std::sin(angle + .5)) * 11;
            auto* head = scene_.addPolygon(arrow, QPen(color), QBrush(color));
            if (removed) head->setOpacity(1 - progress);
        }
        if (!edge.label.isEmpty()) text(scene_, edge.label, path.pointAtPercent(.5), 9, muted);
    };
    for (const auto& edge : current_.edges) drawEdge(edge, false);
    if (progress < 1) for (const auto& edge : previous_.edges) {
        bool exists = false;
        for (const auto& e : current_.edges) if (e.from == edge.from && e.to == edge.to) exists = true;
        if (!exists) drawEdge(edge, true);
    }
    for (auto it = current_.nodes.begin(); it != current_.nodes.end(); ++it) {
        const auto& node = it.value(); QPointF center = positions[it.key()];
        QColor fill = node.focus ? QColor("#ffdf97") : node.visited ? QColor("#c8e8e1") : QColor("#e3f2f4");
        auto* item = scene_.addRect(QRectF(center - QPointF(28, 21), QSizeF(56, 42)), QPen(node.focus ? QColor("#ce8a14") : teal, node.focus ? 2.5 : 1.5), QBrush(fill));
        item->setToolTip(node.label + " = " + node.value);
        auto* value = text(scene_, node.value, {}, 12, ink, true);
        value->setPos(center - QPointF(value->boundingRect().width() / 2, value->boundingRect().height() / 2));
        text(scene_, node.label, center + QPointF(-25, -41), 8, muted);
    }
    if (progress < 1) for (auto it = previous_.nodes.begin(); it != previous_.nodes.end(); ++it) if (!current_.nodes.contains(it.key())) {
        auto center = it->position - QPointF(0, progress * 30);
        auto* item = scene_.addRect(QRectF(center - QPointF(28, 21), QSizeF(56, 42)), QPen(QColor("#cb7777")), QBrush(QColor("#ffe5df")));
        item->setOpacity(1 - progress);
        auto* label = text(scene_, it->value, center - QPointF(13, 15), 12);
        label->setOpacity(1 - progress);
    }
    if (progress >= 1) scene_.setSceneRect(current_.bounds);
}

void Canvas::fitContent() { fitInView(current_.bounds, Qt::KeepAspectRatio); }
void Canvas::wheelEvent(QWheelEvent* event) {
    qreal factor = event->angleDelta().y() > 0 ? 1.12 : 1 / 1.12;
    qreal target = transform().m11() * factor;
    if (target > .08 && target < 4) scale(factor, factor);
    event->accept();
}
void Canvas::saveImage(const QString& file) {
    animation_.stop(); render(1);
    auto bounds = scene_.sceneRect();
    qreal factor = qMin<qreal>(1.5, 4000.0 / qMax(bounds.width(), bounds.height()));
    QImage image((bounds.size() * factor).toSize(), QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor("#f2f6f8")); QPainter painter(&image); painter.setRenderHint(QPainter::Antialiasing);
    scene_.render(&painter, QRectF(QPointF(0, 0), image.size()), bounds);
    painter.end(); image.save(file);
}
