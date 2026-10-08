#include "ui/style/SageComboArrowPainter.h"

#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageStyleDefine.h"

#include <QPainter>
#include <QPointF>
#include <QPolygonF>
#include <QRect>

void SageComboArrowPainter::paint(QPainter& painter, const QRect& arrowBox)
{
    const QPointF center(arrowBox.left() + static_cast<double>(arrowBox.width()) / SAGE_CENTER_DIVISOR,
                         arrowBox.top() + SAGE_ICON_ARROW_HALF_HEIGHT + SAGE_STROKE_CENTER_OFFSET);
    const QPolygonF arrow({
        center + QPointF(-SAGE_ICON_ARROW_HALF_WIDTH, -SAGE_ICON_ARROW_HALF_HEIGHT),
        center + QPointF(SAGE_ICON_ARROW_HALF_WIDTH, -SAGE_ICON_ARROW_HALF_HEIGHT),
        center + QPointF(SAGE_NO_MARGIN, SAGE_ICON_ARROW_TIP),
    });
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(SAGE_COLOR_PRIMARY);
    painter.drawPolygon(arrow);
    painter.restore();
}
