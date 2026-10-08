#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QString>

struct SageSalesAxisStep
{
    double m_value = SAGE_SALES_AXIS_FALLBACK_STEP;
    int m_decimals = SAGE_SALES_AXIS_NO_DECIMALS;
};

class SageSalesFormatter
{
public:
    static QString formatValue(SageSalesMetric metric, double value);
    static QString formatSharePercent(double sharePercent);
    static QString formatDifference(SageSalesMetric metric, double differenceFromTotal);
    static QString formatDelta(SageSalesMetric metric, double change);
    static SageSalesDeltaDirection deltaDirection(SageSalesMetric metric, double change);

    static SageSalesAxisStep niceAxisStep(double rawStep);
    static QString formatAxisTick(SageSalesMetric metric, double tickValue, int stepDecimals);

    static double roundHalfUp(double value);

    static QString mallName(SageMall mall);
    static QString mallShortName(SageMall mall);
    static QString metricLabel(SageSalesMetric metric);
    static SageSalesUnit metricUnit(SageSalesMetric metric);
    static QString unitLabel(SageSalesUnit unit);
    static QString periodLabel(SageSalesPeriod period);

private:
    static QString formatFixed(double value, int decimals);
    static QString formatExact(double value, int decimals);
    static QString formatRateAxisValue(double tickValue, int stepDecimals);
    static QString formatGroupedInteger(double value);
};
