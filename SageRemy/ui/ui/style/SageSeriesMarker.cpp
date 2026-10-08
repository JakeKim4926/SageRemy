#include "ui/style/SageSeriesMarker.h"

#include "ui/style/SageDesignDefine.h"

#include <QPainter>
#include <QPolygonF>
#include <QRectF>

QColor SageSeriesMarker::seriesColor(SageMall mall)
{
    switch (mall) {
    case SageMall::Naver:
        return SAGE_COLOR_SERIES_NAVER;
    case SageMall::Coupang:
        return SAGE_COLOR_SERIES_COUPANG;
    case SageMall::Cafe24:
        return SAGE_COLOR_SERIES_CAFE24;
    case SageMall::Kurly:
        return SAGE_COLOR_SERIES_KURLY;
    }
    return SAGE_COLOR_SERIES_NAVER;
}

void SageSeriesMarker::paint(QPainter& painter, SageMall mall, const QPointF& center, int markerSize,
                             const QColor& color)
{
    const double radius = static_cast<double>(markerSize) / SAGE_CENTER_DIVISOR;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    switch (mall) {
    case SageMall::Naver:
        painter.drawEllipse(center, radius, radius);
        break;
    case SageMall::Coupang: {
        const double halfSide = radius - SAGE_MARKER_SQUARE_INSET;
        painter.drawRect(
            QRectF(center.x() - halfSide, center.y() - halfSide, halfSide + halfSide, halfSide + halfSide));
        break;
    }
    case SageMall::Cafe24: {
        const double reach = radius + SAGE_MARKER_TRIANGLE_OUTSET;
        const double baseY = center.y() + radius - SAGE_MARKER_TRIANGLE_OUTSET;
        painter.drawPolygon(QPolygonF({QPointF(center.x(), center.y() - reach), QPointF(center.x() + reach, baseY),
                                       QPointF(center.x() - reach, baseY)}));
        break;
    }
    case SageMall::Kurly: {
        const double reach = radius + SAGE_MARKER_DIAMOND_OUTSET;
        painter.drawPolygon(
            QPolygonF({QPointF(center.x(), center.y() - reach), QPointF(center.x() + reach, center.y()),
                       QPointF(center.x(), center.y() + reach), QPointF(center.x() - reach, center.y())}));
        break;
    }
    }
    painter.restore();
}
