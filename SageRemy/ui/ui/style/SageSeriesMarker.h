#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QColor>
#include <QPointF>

class QPainter;

class SageSeriesMarker
{
public:
    static QColor seriesColor(SageMall mall);
    static void paint(QPainter& painter, SageMall mall, const QPointF& center, int markerSize, const QColor& color);
};
