#ifndef SHAPEITEM_H
#define SHAPEITEM_H

#include <QGraphicsItem>
#include <QGraphicsLineItem>
#include <QList>
#include <QStringList>

namespace ShapeType {
const QString Ellipse   = QStringLiteral("Эллипс");
const QString Rectangle = QStringLiteral("Прямоугольник");
const QString Polygon   = QStringLiteral("Многоугольник");
inline QStringList all()
{
    QStringList list;
    list << Ellipse << Rectangle << Polygon;
    return list;
}
}

class LinkItem;

// Фигура на сцене. Начало координат элемента - его центр.
class ShapeItem : public QGraphicsItem
{
public:
    ShapeItem(int id, const QString &type, const QSizeF &size);
    ~ShapeItem() override;

    int id() const { return m_id; }
    QString shapeType() const { return m_type; }
    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
               QWidget *widget) override;

    void addLink(LinkItem *l)    { m_links.append(l); }
    void removeLink(LinkItem *l) { m_links.removeAll(l); }
    bool isLinkedWith(const ShapeItem *other) const;

    // общие функции рисования - используются и фигурой, и делегатом
    static QPolygonF polygonFor(const QRectF &r);
    static QColor colorFor(const QString &type);
    static void drawShape(QPainter *p, const QString &type, const QRectF &r);

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    int m_id;
    QString m_type;
    QSizeF m_size;
    QList<LinkItem *> m_links;
};

// Связь - линия между центрами двух фигур
class LinkItem : public QGraphicsLineItem
{
public:
    LinkItem(ShapeItem *a, ShapeItem *b);
    ~LinkItem() override;

    ShapeItem *first() const  { return m_a; }
    ShapeItem *second() const { return m_b; }
    void updateLine();          // пересчитать концы линии

private:
    ShapeItem *m_a;
    ShapeItem *m_b;
};

#endif // SHAPEITEM_H
