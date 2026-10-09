#include "ui/style/SageSeriesMarker.h"

#include "ui/style/SageDesignDefine.h"

#include <QList>
#include <QPainter>
#include <QPolygonF>
#include <QRectF>

#include <algorithm>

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

QPen SageSeriesMarker::seriesPen(SageMall mall, const QColor& color)
{
    QPen pen(color, SAGE_CHART_LINE_WIDTH, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    const double penWidth = SAGE_CHART_LINE_WIDTH;
    if (mall == SageMall::Cafe24) {
        pen.setDashPattern(
            QList<qreal>({SAGE_CHART_CAFE24_DASH_LENGTH / penWidth, SAGE_CHART_CAFE24_DASH_GAP / penWidth}));
    } else if (mall == SageMall::Kurly) {
        pen.setDashPattern(
            QList<qreal>({SAGE_CHART_KURLY_DASH_LENGTH / penWidth, SAGE_CHART_KURLY_DASH_GAP / penWidth}));
    }
    return pen;
}

double SageSeriesMarker::reach(int markerSize, const QPen& outline)
{
    const double radius = static_cast<double>(markerSize) / SAGE_CENTER_DIVISOR;
    const double shapeReach = radius + std::max(SAGE_MARKER_TRIANGLE_OUTSET, SAGE_MARKER_DIAMOND_OUTSET);
    const double miterJoinReach = outline.miterLimit() * outline.widthF() / SAGE_CENTER_DIVISOR;
    return shapeReach + miterJoinReach;
}

void SageSeriesMarker::paint(QPainter& painter, SageMall mall, const QPointF& center, int markerSize,
                             const QColor& color, const QPen& outline)
{
    const double radius = static_cast<double>(markerSize) / SAGE_CENTER_DIVISOR;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(outline);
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
