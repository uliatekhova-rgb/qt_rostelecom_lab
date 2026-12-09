#ifndef FIGUREDELEGATE_H
#define FIGUREDELEGATE_H

#include <QStyledItemDelegate>

// Делегат для столбца "Количество": вместо числа рисует 1, 2 или 3 иконки фигуры
class FigureDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;
};

#endif // FIGUREDELEGATE_H
