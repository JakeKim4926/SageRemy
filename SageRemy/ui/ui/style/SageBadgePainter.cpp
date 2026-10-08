#include "ui/style/SageBadgePainter.h"

#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageStyleDefine.h"

#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPen>
#include <QRectF>

int SageBadgePainter::badgeWidth(const QString& text, int padX)
{
    return QFontMetrics(SageFontCatalog::font(SageFontRole::Caption)).horizontalAdvance(text) + padX + padX;
}

void SageBadgePainter::paint(QPainter& painter, const QRect& rect, const QString& text, const SageBadgeColors& colors,
                             double radius)
{
    if (text.isEmpty()) {
        return;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    const double inset = SAGE_BORDER_THICKNESS * SAGE_STROKE_CENTER_OFFSET;
    const QRectF face = QRectF(rect).adjusted(inset, inset, -inset, -inset);
    painter.setPen(QPen(colors.m_border, SAGE_BORDER_THICKNESS));
    painter.setBrush(colors.m_face);
    painter.drawRoundedRect(face, radius, radius);

    painter.setFont(SageFontCatalog::font(SageFontRole::Caption));
    painter.setPen(colors.m_text);
    painter.drawText(rect, Qt::AlignCenter, text);
    painter.restore();
}
