#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QtTypes>

class SageMallSalesBoard;
class SageSalesPeriodRange;
class SageSalesSummary;
class QDate;
class QDateTime;
class QTime;

struct SageSalesAxisStep
{
    double m_value = SAGE_SALES_AXIS_FALLBACK_STEP;
    int m_decimals = SAGE_SALES_AXIS_NO_DECIMALS;
};

class SageSalesFormatter
{
public:
    static QString formatValue(SageSalesMetric metric, double value);
    static QString formatNumber(SageSalesMetric metric, double value);
    static QString formatValueWithUnit(SageSalesMetric metric, double value);
    static QString formatSharePercent(double sharePercent);
    static QString formatDifference(SageSalesMetric metric, double differenceFromTotal);
    static QString formatDelta(SageSalesMetric metric, double change);
    static QString formatSummaryDelta(const SageSalesSummary& summary, double change);
    static QString formatByteSize(qint64 byteCount);
    static SageSalesDeltaDirection deltaDirection(SageSalesMetric metric, double change);
    static SageSalesDeltaDirection summaryDeltaDirection(const SageSalesSummary& summary, double change);

    static SageSalesAxisStep niceAxisStep(double rawStep);
    static QString formatAxisTick(SageSalesMetric metric, double tickValue, int stepDecimals);
    static QString binAxisLabel(const SageSalesPeriodRange& range, int binIndex);
    static QString binTitle(const SageSalesPeriodRange& range, int binIndex);

    static double roundHalfUp(double value);

    static QString mallName(SageMall mall);
    static QString mallShortName(SageMall mall);
    static QString mallStateLabel(const SageMallSalesStatusDto& status);
    static QString mallErrorLabel(SageMallErrorKind errorKind);
    static QString mallStateCause(const SageMallSalesStatusDto& status, const SageSalesPeriodRange& range);
    static QString singleLineCause(const QString& cause);
    static QString mallErrorCause(const SageMallSalesStatusDto& status);
    static QString joinedErrorText(const QString& text, const QString& addedText);
    static QString metricLabel(SageSalesMetric metric);
    static SageSalesUnit metricUnit(SageSalesMetric metric);
    static QString unitLabel(SageSalesUnit unit);
    static QString periodLabel(SageSalesPeriod period);
    static QString previousPeriodLabel(SageSalesMetric metric, const SageSalesPeriodRange& range);
    static QString comparisonLabel(SageSalesMetric metric, const SageSalesPeriodRange& range);
    static QString totalLabel(SageSalesMetric metric, int mallCount);
    static QStringList totalLabelForms(SageSalesMetric metric, const SageMallSalesBoard& board);
    static QString joinedMallShortNames(const QList<SageMall>& malls);
    static QString salesBasisLabel(SageSalesMetric metric, const SageSalesBasis& basis);
    static QString shippingFeeBasisNote(SageSalesMetric metric);

    static QString formatPeriodDate(const QDate& date);
    static QString hourLabel(const QTime& time);
    static QString dateTimeLabel(const QDateTime& dateTime);
    static QString shortDateTimeLabel(const QDateTime& dateTime);
    static QString kstDateTimeText(const QDateTime& dateTime, const QString& format);
    static QString currentTimeLabel(const QTime& currentTime);
    static QString periodFieldText(const SageSalesPeriodRange& range);
    static QString customFieldText(const QDate& firstDate, const QDate& lastDate);
    static QString periodCaption(SageSalesPeriod period, const SageSalesPeriodRange& range);
    static QString comparisonCaption(SageSalesPeriod period, SageSalesMetric metric, const SageSalesPeriodRange& range);
    static QString emptyRangeChartBody(const SageSalesPeriodRange& range);
    static QString customRangeHint(const QDate& firstDate, const QDate& lastDate, const QDate& referenceDate);
    static QString calendarMonthTitle(const QDate& month);
    static QString todayPopupTitle(const QDate& referenceDate);
    static SageMallServerResponseState shownServerResponseState(const SageMallSalesStatusDto& status);
    static QString serverResponseBoxText(const SageMallSalesStatusDto& status);
    static QString serverResponseReportText(const SageMallSalesStatusDto& status);
    static QString errorReportText(const QList<SageMallSalesStatusDto>& errorStatuses, const QString& periodText,
                                   const QDateTime& syncTime, const QString& appVersion);

private:
    static QString formatFixed(double value, int decimals);
    static QString formatExact(double value, int decimals);
    static QString formatRateAxisValue(double tickValue, int stepDecimals);
    static QString formatGroupedInteger(double value);
    static QString emptyRangeCause(const SageSalesPeriodRange& range);
    static QString excludedStateCounts(const SageMallSalesBoard& board);
    static void appendStateCount(int mallCount, const QString& stateLabel, QStringList& outStateCounts);
    static QString errorReportMallBlock(const SageMallSalesStatusDto& status);
    static QString errorReportField(const QString& label, const QString& value);
    static QString withDetailHint(const QString& note, const QString& detailHint, bool hasDetail);
};
