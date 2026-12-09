#include "shapeitem.h"

#include <QPainter>
#include <QPen>
#include <QBrush>

// ---------------- ShapeItem ----------------

ShapeItem::ShapeItem(int id, const QString &type, const QSizeF &size)
    : m_id(id), m_type(type), m_size(size)
{
    setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
}

ShapeItem::~ShapeItem()
{
    // Удаляем все связи фигуры. Копия списка нужна, т.к. деструктор
    // LinkItem сам вычёркивает себя из m_links.
    const QList<LinkItem *> copy = m_links;
    qDeleteAll(copy);
}

QRectF ShapeItem::boundingRect() const
{
    return QRectF(-m_size.width() / 2, -m_size.height() / 2,
                  m_size.width(), m_size.height()).adjusted(-2, -2, 2, 2);
}

void ShapeItem::paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *)
{
    p->setRenderHint(QPainter::Antialiasing);
    const QRectF r(-m_size.width() / 2, -m_size.height() / 2,
                   m_size.width(), m_size.height());

    p->setPen(QPen(isSelected() ? Qt::red : Qt::black, isSelected() ? 3 : 1.5));
    p->setBrush(colorFor(m_type));
    drawShape(p, m_type, r);

    p->setPen(Qt::black);
    p->drawText(r, Qt::AlignCenter, QString::number(m_id));   // номер фигуры
}

bool ShapeItem::isLinkedWith(const ShapeItem *other) const
{
    for (const LinkItem *l : m_links)
        if (l->first() == other || l->second() == other)
            return true;
    return false;
}

QPolygonF ShapeItem::polygonFor(const QRectF &r)
{
    // шестиугольник, вписанный в прямоугольник r
    const qreal dx = r.width() * 0.25;
    const qreal cy = r.center().y();
    QPolygonF poly;
    poly << QPointF(r.left() + dx,  r.top())
         << QPointF(r.right() - dx, r.top())
         << QPointF(r.right(),      cy)
         << QPointF(r.right() - dx, r.bottom())
         << QPointF(r.left() + dx,  r.bottom())
         << QPointF(r.left(),       cy);
    return poly;
}

QColor ShapeItem::colorFor(const QString &type)
{
    if (type == ShapeType::Ellipse)   return QColor(150, 200, 255);
    if (type == ShapeType::Rectangle) return QColor(160, 230, 160);
    return QColor(255, 225, 130);
}

void ShapeItem::drawShape(QPainter *p, const QString &type, const QRectF &r)
{
    if (type == ShapeType::Ellipse)
        p->drawEllipse(r);
    else if (type == ShapeType::Rectangle)
        p->drawRect(r);
    else
        p->drawPolygon(polygonFor(r));
}

QVariant ShapeItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    // фигуру подвинули - линии должны "поехать" за ней
    if (change == ItemPositionHasChanged)
        for (LinkItem *l : qAsConst(m_links))
            l->updateLine();
    return QGraphicsItem::itemChange(change, value);
}

// ---------------- LinkItem ----------------

LinkItem::LinkItem(ShapeItem *a, ShapeItem *b)
    : m_a(a), m_b(b)
{
    setPen(QPen(Qt::darkGray, 2));
    setZValue(-1);                  // линии рисуем под фигурами
    m_a->addLink(this);
    m_b->addLink(this);
    updateLine();
}

LinkItem::~LinkItem()
{
    m_a->removeLink(this);
    m_b->removeLink(this);
}

void LinkItem::updateLine()
{
    setLine(QLineF(m_a->pos(), m_b->pos()));
}
