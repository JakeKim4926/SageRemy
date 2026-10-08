#pragma once

#include <QColor>

class QModelIndex;
class QPainter;
class QRect;
class QStyleOptionViewItem;

class SageTableRowPainter
{
public:
    static bool isHoveredRow(const QStyleOptionViewItem& option, const QModelIndex& index);
    static QColor rowColor(const QStyleOptionViewItem& option, const QModelIndex& index);
    static bool hasBottomLine(const QStyleOptionViewItem& option, const QModelIndex& index);
    static void paintGridLine(QPainter& painter, const QRect& cellRect);
};
