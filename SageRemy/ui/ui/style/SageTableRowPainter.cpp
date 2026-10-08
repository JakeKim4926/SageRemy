#include "ui/style/SageTableRowPainter.h"

#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageTableView.h"

#include <QModelIndex>
#include <QPainter>
#include <QRect>
#include <QStyleOptionViewItem>

bool SageTableRowPainter::isHoveredRow(const QStyleOptionViewItem& option, const QModelIndex& index)
{
    const SageTableView* tableView = qobject_cast<const SageTableView*>(option.widget);
    return tableView != nullptr && tableView->hoveredRow() == index.row();
}

QColor SageTableRowPainter::rowColor(const QStyleOptionViewItem& option, const QModelIndex& index)
{
    if (isHoveredRow(option, index)) {
        return SAGE_COLOR_LIST_ROW_HOVER;
    }
    return index.row() % SAGE_TABLE_STRIPE_PERIOD == SAGE_TABLE_STRIPED_REMAINDER ? SAGE_COLOR_LIST_ROW_ALT
                                                                                  : SAGE_COLOR_PANEL;
}

bool SageTableRowPainter::hasBottomLine(const QStyleOptionViewItem& option, const QModelIndex& index)
{
    const SageTableView* tableView = qobject_cast<const SageTableView*>(option.widget);
    return tableView == nullptr || tableView->hasRowBottomLine(index.row());
}

void SageTableRowPainter::paintGridLine(QPainter& painter, const QRect& cellRect)
{
    painter.fillRect(QRect(cellRect.left(), cellRect.top() + cellRect.height() - SAGE_LIST_GRID_THICKNESS,
                           cellRect.width(), SAGE_LIST_GRID_THICKNESS),
                     SAGE_COLOR_LIST_GRID);
}
