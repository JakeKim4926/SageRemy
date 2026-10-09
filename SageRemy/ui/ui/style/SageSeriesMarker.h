#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QColor>
#include <QPen>
#include <QPointF>

class QPainter;

class SageSeriesMarker
{
public:
    static QColor seriesColor(SageMall mall);
    static QPen seriesPen(SageMall mall, const QColor& color);
    static double reach(int markerSize, const QPen& outline);
    static void paint(QPainter& painter, SageMall mall, const QPointF& center, int markerSize, const QColor& color,
                      const QPen& outline = QPen(Qt::NoPen));
};
