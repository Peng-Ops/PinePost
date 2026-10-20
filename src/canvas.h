#pragma once
#include "model.h"
#include <QGraphicsView>
#include <QVariantAnimation>

class Canvas : public QGraphicsView {
    Q_OBJECT
public:
    explicit Canvas(QWidget* parent = nullptr);
    void showWorld(const World& world, bool animate = true, int duration = 280);
    void fitContent();
    void saveImage(const QString& file);
protected:
    void wheelEvent(QWheelEvent* event) override;
private:
    struct Node { QPointF position; QString value, label, structure; bool focus = false, visited = false; };
    struct Edge { QString from, to, label; bool directed = true; };
    struct Card { QRectF bounds; QString title, subtitle; QVector<QPointF> emptySlots; QStringList slotLabels; };
    struct Layout { QMap<QString, Node> nodes; QVector<Edge> edges; QVector<Card> cards; QRectF bounds; };
    QGraphicsScene scene_;
    QVariantAnimation animation_;
    Layout previous_, current_;
    static Layout layout(const World& world);
    void render(qreal progress);
};
