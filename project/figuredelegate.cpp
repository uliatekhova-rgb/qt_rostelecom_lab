#include "figuredelegate.h"
#include "database.h"
#include "shapeitem.h"

#include <QApplication>
#include <QPainter>

void FigureDelegate::paint(QPainter *p, const QStyleOptionViewItem &option,
                           const QModelIndex &index) const
{
    // 1. Рисуем фон ячейки (с учётом выделения), но без текста-числа
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    opt.text.clear();
    const QWidget *w = opt.widget;
    QStyle *style = w ? w->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, p, w);

    // 2. Сколько фигур этого типа и какого именно типа
    const int count = index.data().toInt();
    if (count < 1)
        return;
    const QString type = index.sibling(index.row(), Col::Type).data().toString();

    // 3. Правило из задания: 1..3 -> 1 иконка, 4..10 -> 2, больше 10 -> 3
    const int n = count > 10 ? 3 : (count >= 4 ? 2 : 1);

    // 4. Рисуем n иконок по центру ячейки
    const qreal h  = qMin(opt.rect.height() - 8, 22);
    const qreal iw = h * 1.3;
    const qreal gap = 6;
    const qreal total = n * iw + (n - 1) * gap;
    qreal x = opt.rect.center().x() - total / 2;
    const qreal y = opt.rect.center().y() - h / 2;

    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(Qt::black, 1.2));
    p->setBrush(ShapeItem::colorFor(type));
    for (int i = 0; i < n; ++i) {
        ShapeItem::drawShape(p, type, QRectF(x, y, iw, h));
        x += iw + gap;
    }
    p->restore();
}

QSize FigureDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{
    return QSize(110, 32);
}
