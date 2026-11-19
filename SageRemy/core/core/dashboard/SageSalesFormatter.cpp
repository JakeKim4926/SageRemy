#include "core/dashboard/SageSalesFormatter.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesBoard.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"

#include <QDate>
#include <QDateTime>
#include <QLocale>
#include <QStringList>
#include <QTime>
#include <QTimeZone>

#include <algorithm>
#include <cmath>
#include <optional>

namespace {

QLocale koreanLocale()
{
    return QLocale(QLocale::Korean, QLocale::SouthKorea);
}

}

QString SageSalesFormatter::formatValue(SageSalesMetric metric, double value)
{
    if (metric == SageSalesMetric::ConversionRate) {
        return SAGE_UI_SALES_PERCENT_FORMAT.arg(formatNumber(metric, value));
    }
    return formatNumber(metric, value);
}

QString SageSalesFormatter::formatNumber(SageSalesMetric metric, double value)
{
    if (metric == SageSalesMetric::ConversionRate) {
        return formatFixed(value, SAGE_SALES_RATE_DECIMALS);
    }
    return formatGroupedInteger(roundHalfUp(value));
}

QString SageSalesFormatter::formatValueWithUnit(SageSalesMetric metric, double value)
{
    const SageSalesUnit unit = metricUnit(metric);
    if (unit == SageSalesUnit::Percent) {
        return formatValue(metric, value);
    }
    return SAGE_UI_SALES_VALUE_UNIT_FORMAT.arg(formatValue(metric, value), unitLabel(unit));
}

QString SageSalesFormatter::formatByteSize(qint64 byteCount)
{
    if (byteCount < SAGE_BYTES_PER_KB) {
        return SAGE_UI_BYTE_SIZE_B_FORMAT.arg(formatGroupedInteger(static_cast<double>(byteCount)));
    }
    if (byteCount >= SAGE_BYTES_PER_MB) {
        return SAGE_UI_BYTE_SIZE_MB_FORMAT.arg(
            formatFixed(static_cast<double>(byteCount) / SAGE_BYTES_PER_MB, SAGE_BYTE_SIZE_MB_DECIMALS));
    }
    return SAGE_UI_BYTE_SIZE_KB_FORMAT.arg(
        formatGroupedInteger(roundHalfUp(static_cast<double>(byteCount) / SAGE_BYTES_PER_KB)));
}

QString SageSalesFormatter::formatSharePercent(double sharePercent)
{
    return SAGE_UI_SALES_PERCENT_FORMAT.arg(formatFixed(sharePercent, SAGE_SALES_SHARE_DECIMALS));
}

QString SageSalesFormatter::formatDifference(SageSalesMetric metric, double differenceFromTotal)
{
    const QString sign =
        differenceFromTotal >= SAGE_SALES_EMPTY_VALUE ? SAGE_UI_SALES_PLUS_SIGN : SAGE_UI_SALES_MINUS_SIGN;
    const double distance = std::abs(differenceFromTotal);
    if (metric == SageSalesMetric::ConversionRate) {
        return SAGE_UI_SALES_DIFF_POINT_FORMAT.arg(sign, formatFixed(distance, SAGE_SALES_RATE_DELTA_DECIMALS));
    }
    return SAGE_UI_SALES_DIFF_PERCENT_FORMAT.arg(sign, formatFixed(distance, SAGE_SALES_DELTA_DECIMALS));
}

QString SageSalesFormatter::formatDelta(SageSalesMetric metric, double change)
{
    const SageSalesDeltaDirection direction = deltaDirection(metric, change);
    QString mark = SAGE_UI_SALES_FLAT_MARK;
    if (direction == SageSalesDeltaDirection::Up) {
        mark = SAGE_UI_SALES_UP_MARK;
    } else if (direction == SageSalesDeltaDirection::Down) {
        mark = SAGE_UI_SALES_DOWN_MARK;
    }
    const double shownChange = direction == SageSalesDeltaDirection::Flat ? SAGE_SALES_EMPTY_VALUE : std::abs(change);

    if (metric == SageSalesMetric::ConversionRate) {
        return SAGE_UI_SALES_DELTA_POINT_FORMAT.arg(mark, formatFixed(shownChange, SAGE_SALES_RATE_DELTA_DECIMALS));
    }
    return SAGE_UI_SALES_DELTA_PERCENT_FORMAT.arg(mark, formatFixed(shownChange, SAGE_SALES_DELTA_DECIMALS));
}

QString SageSalesFormatter::formatSummaryDelta(const SageSalesSummary& summary, double change)
{
    if (!summary.isChangeComparable()) {
        return SAGE_UI_AMOUNT_EMPTY_MARK;
    }
    return formatDelta(summary.metric(), change);
}

SageSalesDeltaDirection SageSalesFormatter::deltaDirection(SageSalesMetric metric, double change)
{
    const double flatLimit =
        metric == SageSalesMetric::ConversionRate ? SAGE_SALES_RATE_DELTA_FLAT_LIMIT : SAGE_SALES_DELTA_FLAT_LIMIT;
    if (std::abs(change) < flatLimit) {
        return SageSalesDeltaDirection::Flat;
    }
    return change > SAGE_SALES_EMPTY_VALUE ? SageSalesDeltaDirection::Up : SageSalesDeltaDirection::Down;
}

SageSalesDeltaDirection SageSalesFormatter::summaryDeltaDirection(const SageSalesSummary& summary, double change)
{
    if (!summary.isChangeComparable()) {
        return SageSalesDeltaDirection::NotCompared;
    }
    return deltaDirection(summary.metric(), change);
}

SageSalesAxisStep SageSalesFormatter::niceAxisStep(double rawStep)
{
    SageSalesAxisStep step;
    if (!(rawStep > SAGE_SALES_EMPTY_VALUE)) {
        return step;
    }

    const int exponent = static_cast<int>(std::floor(std::log10(rawStep)));
    const double power = std::pow(SAGE_SALES_AXIS_DECIMAL_BASE, exponent);
    const double fraction = rawStep / power;
    const int exponentDecimals = std::max(SAGE_SALES_AXIS_NO_DECIMALS, -exponent);

    double mantissa = SAGE_SALES_AXIS_STEP_TEN;
    step.m_decimals = std::max(SAGE_SALES_AXIS_NO_DECIMALS, -(exponent + SAGE_SALES_AXIS_TEN_EXPONENT_SHIFT));
    if (fraction <= SAGE_SALES_AXIS_STEP_ONE) {
        mantissa = SAGE_SALES_AXIS_STEP_ONE;
        step.m_decimals = exponentDecimals;
    } else if (fraction <= SAGE_SALES_AXIS_STEP_TWO) {
        mantissa = SAGE_SALES_AXIS_STEP_TWO;
        step.m_decimals = exponentDecimals;
    } else if (fraction <= SAGE_SALES_AXIS_STEP_TWO_HALF) {
        mantissa = SAGE_SALES_AXIS_STEP_TWO_HALF;
        step.m_decimals = std::max(SAGE_SALES_AXIS_NO_DECIMALS, SAGE_SALES_AXIS_TWO_HALF_EXTRA_DECIMALS - exponent);
    } else if (fraction <= SAGE_SALES_AXIS_STEP_FIVE) {
        mantissa = SAGE_SALES_AXIS_STEP_FIVE;
        step.m_decimals = exponentDecimals;
    }
    step.m_value = mantissa * power;
    return step;
}

QString SageSalesFormatter::formatAxisTick(SageSalesMetric metric, double tickValue, int stepDecimals)
{
    if (tickValue == SAGE_SALES_EMPTY_VALUE) {
        return formatExact(tickValue, SAGE_SALES_AXIS_NO_DECIMALS);
    }
    if (metric == SageSalesMetric::ConversionRate) {
        return SAGE_UI_SALES_PERCENT_FORMAT.arg(formatRateAxisValue(tickValue, stepDecimals));
    }
    if (metric == SageSalesMetric::Revenue || metric == SageSalesMetric::AverageOrderValue) {
        if (tickValue >= SAGE_SALES_AXIS_EOK) {
            return SAGE_UI_SALES_AXIS_EOK_FORMAT.arg(
                formatExact(tickValue / SAGE_SALES_AXIS_EOK, stepDecimals + SAGE_SALES_AXIS_EOK_DECIMALS));
        }
        if (tickValue >= SAGE_SALES_AXIS_MAN) {
            return SAGE_UI_SALES_AXIS_MAN_FORMAT.arg(
                formatExact(tickValue / SAGE_SALES_AXIS_MAN, stepDecimals + SAGE_SALES_AXIS_MAN_DECIMALS));
        }
    }
    const double exactValue = formatFixed(tickValue, stepDecimals).toDouble();
    return koreanLocale().toString(exactValue, 'f', QLocale::FloatingPointShortest);
}

QString SageSalesFormatter::binAxisLabel(const SageSalesPeriodRange& range, int binIndex)
{
    if (range.binUnit() == SageSalesBinUnit::Hour) {
        return SAGE_UI_SALES_HOUR_AXIS_FORMAT.arg(range.startTime().hour() + binIndex);
    }
    return koreanLocale().toString(range.firstDate().addDays(binIndex), SAGE_UI_SALES_DAY_AXIS_FORMAT);
}

QString SageSalesFormatter::binTitle(const SageSalesPeriodRange& range, int binIndex)
{
    if (range.binUnit() == SageSalesBinUnit::Hour) {
        const int hour = range.startTime().hour() + binIndex;
        const QTime binStart(hour, SAGE_SALES_HOUR_START_MINUTE);
        const QTime binEnd = hour == range.endTime().hour()
                                 ? range.endTime()
                                 : QTime(hour + SAGE_SALES_ONE_HOUR, SAGE_SALES_HOUR_START_MINUTE);
        return SAGE_UI_SALES_HOUR_TITLE_FORMAT.arg(binStart.toString(SAGE_UI_SALES_HOUR_TIME_FORMAT),
                                                   binEnd.toString(SAGE_UI_SALES_HOUR_TIME_FORMAT));
    }
    return koreanLocale().toString(range.firstDate().addDays(binIndex), SAGE_UI_SALES_DAY_TITLE_FORMAT);
}

double SageSalesFormatter::roundHalfUp(double value)
{
    const double floorValue = std::floor(value);
    return value - floorValue >= SAGE_SALES_ROUND_HALF ? floorValue + SAGE_SALES_ROUND_STEP : floorValue;
}

QString SageSalesFormatter::mallName(SageMall mall)
{
    switch (mall) {
    case SageMall::Naver:
        return SAGE_UI_MALL_NAVER_NAME;
    case SageMall::Coupang:
        return SAGE_UI_MALL_COUPANG_NAME;
    case SageMall::Cafe24:
        return SAGE_UI_MALL_CAFE24_NAME;
    case SageMall::Kurly:
        return SAGE_UI_MALL_KURLY_NAME;
    }
    return QString();
}

QString SageSalesFormatter::mallShortName(SageMall mall)
{
    switch (mall) {
    case SageMall::Naver:
        return SAGE_UI_MALL_NAVER_SHORT_NAME;
    case SageMall::Coupang:
        return SAGE_UI_MALL_COUPANG_SHORT_NAME;
    case SageMall::Cafe24:
        return SAGE_UI_MALL_CAFE24_SHORT_NAME;
    case SageMall::Kurly:
        return SAGE_UI_MALL_KURLY_SHORT_NAME;
    }
    return QString();
}

QString SageSalesFormatter::mallStateLabel(const SageMallSalesStatusDto& status)
{
    switch (status.m_state) {
    case SageMallSalesState::Normal:
        return SAGE_UI_MALL_STATE_NORMAL;
    case SageMallSalesState::Loading:
    case SageMallSalesState::Refreshing:
        return SAGE_UI_MALL_STATE_LOADING;
    case SageMallSalesState::Error:
        return mallErrorLabel(status.m_errorKind);
    case SageMallSalesState::Unlinked:
        return SAGE_UI_MALL_STATE_UNLINKED;
    case SageMallSalesState::NotProvided:
        return SAGE_UI_MALL_STATE_NOT_PROVIDED;
    case SageMallSalesState::EmptyRange:
        return SAGE_UI_MALL_STATE_EMPTY_RANGE;
    }
    return QString();
}

QString SageSalesFormatter::mallErrorLabel(SageMallErrorKind errorKind)
{
    switch (errorKind) {
    case SageMallErrorKind::Connection:
        return SAGE_UI_MALL_STATE_ERROR;
    case SageMallErrorKind::RocketGrowth:
        return SAGE_UI_MALL_STATE_ROCKET_GROWTH_ERROR;
    }
    return QString();
}

QString SageSalesFormatter::mallStateCause(const SageMallSalesStatusDto& status, const SageSalesPeriodRange& range)
{
    switch (status.m_state) {
    case SageMallSalesState::Normal:
    case SageMallSalesState::Refreshing:
        return QString();
    case SageMallSalesState::Loading:
        return SAGE_UI_SALES_CAUSE_LOADING;
    case SageMallSalesState::Error:
        return status.m_errorCause;
    case SageMallSalesState::Unlinked:
        return SAGE_UI_SALES_CAUSE_UNLINKED;
    case SageMallSalesState::NotProvided:
        return SAGE_UI_SALES_CAUSE_NOT_PROVIDED;
    case SageMallSalesState::EmptyRange:
        return emptyRangeCause(range);
    }
    return QString();
}

QString SageSalesFormatter::singleLineCause(const QString& cause)
{
    QStringList lines;
    const QStringList rawLines = cause.split(SAGE_SALES_CAUSE_LINE_BREAK);
    for (const QString& rawLine : rawLines) {
        const QString line = rawLine.simplified();
        if (!line.isEmpty()) {
            lines.append(line);
        }
    }
    return lines.join(SAGE_UI_SALES_CAUSE_LINE_SEPARATOR);
}

QString SageSalesFormatter::mallErrorCause(const SageMallSalesStatusDto& status)
{
    if (status.m_state != SageMallSalesState::Error) {
        return QString();
    }
    return status.m_errorCause;
}

QString SageSalesFormatter::joinedErrorText(const QString& text, const QString& addedText)
{
    if (addedText.isEmpty()) {
        return text;
    }
    if (text.isEmpty()) {
        return addedText;
    }
    return SAGE_ERROR_TEXT_JOIN_FORMAT.arg(text, addedText);
}

QString SageSalesFormatter::metricLabel(SageSalesMetric metric)
{
    switch (metric) {
    case SageSalesMetric::Revenue:
        return SAGE_UI_METRIC_REVENUE;
    case SageSalesMetric::Visitors:
        return SAGE_UI_METRIC_VISITORS;
    case SageSalesMetric::AverageOrderValue:
        return SAGE_UI_METRIC_AVERAGE_ORDER_VALUE;
    case SageSalesMetric::ConversionRate:
        return SAGE_UI_METRIC_CONVERSION_RATE;
    }
    return QString();
}

QString SageSalesFormatter::salesBasisLabel(SageSalesMetric metric, const SageSalesBasis& basis)
{
    const QString refundText =
        basis.m_isRefundDeducted ? SAGE_UI_SALES_BASIS_REFUND_DEDUCTED : SAGE_UI_SALES_BASIS_REFUND_INCLUDED;
    if (!SageSalesSummary::isShippingFeeIncludableMetric(metric)) {
        return refundText;
    }
    const QString shippingFeeText = basis.m_isShippingFeeIncluded ? SAGE_UI_SALES_BASIS_SHIPPING_FEE_INCLUDED
                                                                  : SAGE_UI_SALES_BASIS_SHIPPING_FEE_EXCLUDED;
    return SAGE_UI_SALES_PAIR_FORMAT.arg(refundText, shippingFeeText);
}

QString SageSalesFormatter::shippingFeeBasisNote(SageSalesMetric metric)
{
    if (SageSalesSummary::isShippingFeeIncludableMetric(metric)) {
        return SAGE_UI_SALES_BASIS_SHIPPING_FEE_NOTE;
    }
    if (metric == SageSalesMetric::AverageOrderValue) {
        return SAGE_UI_SALES_BASIS_SHIPPING_FEE_EXCLUDED_FORMAT.arg(metricLabel(metric));
    }
    return SAGE_UI_SALES_BASIS_NOT_APPLIED_FORMAT.arg(metricLabel(metric));
}

SageSalesUnit SageSalesFormatter::metricUnit(SageSalesMetric metric)
{
    if (metric == SageSalesMetric::Visitors) {
        return SageSalesUnit::Person;
    }
    if (metric == SageSalesMetric::ConversionRate) {
        return SageSalesUnit::Percent;
    }
    return SageSalesUnit::Won;
}

QString SageSalesFormatter::unitLabel(SageSalesUnit unit)
{
    switch (unit) {
    case SageSalesUnit::Won:
        return SAGE_UI_UNIT_WON;
    case SageSalesUnit::Person:
        return SAGE_UI_UNIT_PERSON;
    case SageSalesUnit::Percent:
        return SAGE_UI_UNIT_PERCENT;
    }
    return QString();
}

QString SageSalesFormatter::periodLabel(SageSalesPeriod period)
{
    switch (period) {
    case SageSalesPeriod::Today:
        return SAGE_UI_PERIOD_TODAY;
    case SageSalesPeriod::RecentWeek:
        return SAGE_UI_PERIOD_RECENT_DAYS_FORMAT.arg(SAGE_RECENT_WEEK_DAYS);
    case SageSalesPeriod::RecentMonth:
        return SAGE_UI_PERIOD_RECENT_DAYS_FORMAT.arg(SAGE_RECENT_MONTH_DAYS);
    case SageSalesPeriod::Custom:
        return SAGE_UI_PERIOD_CUSTOM;
    }
    return QString();
}

QString SageSalesFormatter::previousPeriodLabel(SageSalesMetric metric, const SageSalesPeriodRange& range)
{
    if (SageSalesSummary::metricComparisonScope(metric, range) == SageSalesComparisonScope::CompletedHours) {
        return SAGE_UI_SALES_PREVIOUS_UNTIL_HOUR_FORMAT.arg(hourLabel(range.completedHoursEndTime()));
    }
    if (range.binUnit() == SageSalesBinUnit::Hour) {
        return SAGE_UI_SALES_PREVIOUS_SAME_HOURS;
    }
    return SAGE_UI_SALES_PREVIOUS_DAYS_FORMAT.arg(range.dayCount());
}

QString SageSalesFormatter::comparisonLabel(SageSalesMetric metric, const SageSalesPeriodRange& range)
{
    switch (SageSalesSummary::metricComparisonScope(metric, range)) {
    case SageSalesComparisonScope::CompletedHours:
        return SAGE_UI_SALES_COMPARED_UNTIL_HOUR_FORMAT.arg(hourLabel(range.completedHoursEndTime()));
    case SageSalesComparisonScope::NoCompletedHour: {
        const std::optional<QTime> firstHourEndTime = range.firstHourEndTime();
        if (firstHourEndTime.has_value()) {
            return SAGE_UI_SALES_COMPARED_FROM_HOUR_FORMAT.arg(hourLabel(*firstHourEndTime));
        }
        break;
    }
    case SageSalesComparisonScope::WholeRange:
        break;
    }
    return SAGE_UI_SALES_COMPARED_FORMAT.arg(previousPeriodLabel(metric, range));
}

QString SageSalesFormatter::totalLabel(SageSalesMetric metric, int mallCount)
{
    const QString totalName =
        SageSalesSummary::isAdditiveMetric(metric) ? SAGE_UI_SALES_TOTAL_SUM : SAGE_UI_SALES_TOTAL_OVERALL;
    return SAGE_UI_SALES_TOTAL_LABEL_FORMAT.arg(totalName).arg(mallCount);
}

QStringList SageSalesFormatter::totalLabelForms(SageSalesMetric metric, const SageMallSalesBoard& board)
{
    const int dataMallCount = board.dataMallCount();
    const QString totalHead = totalLabel(metric, dataMallCount);
    const QList<SageMall> noDataMalls = board.noDataMalls();
    if (dataMallCount == SAGE_SALES_MALL_COUNT_NONE || noDataMalls.isEmpty()) {
        return {totalHead};
    }
    return {SAGE_UI_SALES_EXCLUDED_LABEL_FORMAT.arg(totalHead, joinedMallShortNames(noDataMalls)),
            SAGE_UI_SALES_PARENTHESIZED_LABEL_FORMAT.arg(totalHead, excludedStateCounts(board)),
            SAGE_UI_SALES_EXCLUDED_LABEL_FORMAT.arg(totalHead, SAGE_UI_SALES_MALL_COUNT_FORMAT.arg(noDataMalls.size())),
            totalHead};
}

QString SageSalesFormatter::joinedMallShortNames(const QList<SageMall>& malls)
{
    QStringList names;
    for (const SageMall mall : malls) {
        names.append(mallShortName(mall));
    }
    return names.join(SAGE_UI_SALES_NAME_SEPARATOR);
}

QString SageSalesFormatter::formatPeriodDate(const QDate& date)
{
    return koreanLocale().toString(date, SAGE_UI_PERIOD_DATE_FORMAT);
}

QString SageSalesFormatter::hourLabel(const QTime& time)
{
    return time.toString(SAGE_UI_SALES_HOUR_TIME_FORMAT);
}

QString SageSalesFormatter::dateTimeLabel(const QDateTime& dateTime)
{
    const QDateTime kstDateTime = dateTime.toTimeZone(kstTimeZone());
    return SAGE_UI_SALES_SYNC_TIME_FORMAT.arg(formatPeriodDate(kstDateTime.date()), hourLabel(kstDateTime.time()));
}

QString SageSalesFormatter::shortDateTimeLabel(const QDateTime& dateTime)
{
    return kstDateTimeText(dateTime, SAGE_UI_SALES_LAST_SUCCESS_TIME_FORMAT);
}

QString SageSalesFormatter::kstDateTimeText(const QDateTime& dateTime, const QString& format)
{
    return dateTime.toTimeZone(kstTimeZone()).toString(format);
}

QString SageSalesFormatter::currentTimeLabel(const QTime& currentTime)
{
    return SAGE_UI_PERIOD_CURRENT_TIME_FORMAT.arg(hourLabel(currentTime));
}

QString SageSalesFormatter::periodFieldText(const SageSalesPeriodRange& range)
{
    if (range.binUnit() == SageSalesBinUnit::Hour) {
        const QString endText =
            range.isEndCurrentTime() ? currentTimeLabel(range.endTime()) : hourLabel(range.endTime());
        return SAGE_UI_PERIOD_RANGE_FORMAT.arg(hourLabel(range.startTime()), endText);
    }
    return customFieldText(range.firstDate(), range.lastDate());
}

QString SageSalesFormatter::customFieldText(const QDate& firstDate, const QDate& lastDate)
{
    if (!lastDate.isValid()) {
        return SAGE_UI_PERIOD_OPEN_RANGE_FORMAT.arg(formatPeriodDate(firstDate));
    }
    return SAGE_UI_PERIOD_RANGE_FORMAT.arg(formatPeriodDate(firstDate), formatPeriodDate(lastDate));
}

QString SageSalesFormatter::periodCaption(SageSalesPeriod period, const SageSalesPeriodRange& range)
{
    if (period == SageSalesPeriod::Today) {
        if (range.isEmpty()) {
            return SAGE_UI_PERIOD_EMPTY_RANGE;
        }
        return SAGE_UI_PERIOD_CAPTION_TODAY_FORMAT.arg(range.startTime().toString(SAGE_UI_SALES_HOUR_TIME_FORMAT),
                                                       range.endTime().toString(SAGE_UI_SALES_HOUR_TIME_FORMAT));
    }
    if (period == SageSalesPeriod::Custom) {
        return SAGE_UI_PERIOD_CAPTION_CUSTOM_FORMAT.arg(range.dayCount())
            .arg(formatPeriodDate(range.previousFirstDate()), formatPeriodDate(range.previousLastDate()));
    }
    const QLocale locale = koreanLocale();
    return SAGE_UI_PERIOD_CAPTION_RECENT_FORMAT
        .arg(locale.toString(range.firstDate(), SAGE_UI_PERIOD_SHORT_DATE_FORMAT),
             locale.toString(range.lastDate(), SAGE_UI_PERIOD_SHORT_DATE_FORMAT))
        .arg(range.dayCount())
        .arg(locale.toString(range.previousFirstDate(), SAGE_UI_PERIOD_SHORT_DATE_FORMAT),
             locale.toString(range.previousLastDate(), SAGE_UI_PERIOD_SHORT_DATE_FORMAT));
}

QString SageSalesFormatter::comparisonCaption(SageSalesPeriod period, SageSalesMetric metric,
                                              const SageSalesPeriodRange& range)
{
    if (SageSalesSummary::metricComparisonScope(metric, range) == SageSalesComparisonScope::CompletedHours) {
        return SAGE_UI_PERIOD_CAPTION_VISITOR_HOURS_FORMAT.arg(hourLabel(range.completedHoursEndTime()))
            .arg(SAGE_SALES_ONE_HOUR);
    }
    return periodCaption(period, range);
}

QString SageSalesFormatter::emptyRangeChartBody(const SageSalesPeriodRange& range)
{
    return SAGE_UI_SALES_CHART_EMPTY_RANGE_BODY_FORMAT.arg(
        hourLabel(range.startTime()), hourLabel(range.endTime()),
        hourLabel(range.startTime().addSecs(SAGE_SALES_SECONDS_PER_MINUTE)));
}

QString SageSalesFormatter::customRangeHint(const QDate& firstDate, const QDate& lastDate, const QDate& referenceDate)
{
    if (lastDate.isValid()) {
        const qint64 dayCount = firstDate.daysTo(lastDate) + SAGE_SALES_ONE_DAY;
        return SAGE_UI_PERIOD_HINT_SELECTED_FORMAT.arg(dayCount)
            .arg(SAGE_CUSTOM_PERIOD_MAX_DAYS)
            .arg(SAGE_CUSTOM_PERIOD_LEAP_MAX_DAYS);
    }
    const QDate lastLimit = SageSalesPeriodRange::customLastDateLimit(firstDate);
    const qint64 limitDayCount = firstDate.daysTo(lastLimit) + SAGE_SALES_ONE_DAY;
    return SAGE_UI_PERIOD_HINT_PICK_END_FORMAT.arg(limitDayCount)
        .arg(formatPeriodDate(std::max(SageSalesPeriodRange::customFirstDateLimit(firstDate),
                                       SageSalesPeriodRange::customEarliestDate(referenceDate))),
             formatPeriodDate(std::min(lastLimit, referenceDate)));
}

QString SageSalesFormatter::calendarMonthTitle(const QDate& month)
{
    return SAGE_UI_PERIOD_MONTH_TITLE_FORMAT.arg(month.year()).arg(month.month());
}

QString SageSalesFormatter::todayPopupTitle(const QDate& referenceDate)
{
    return SAGE_UI_SALES_PAIR_FORMAT.arg(SAGE_UI_PERIOD_TODAY,
                                         koreanLocale().toString(referenceDate, SAGE_UI_PERIOD_DATE_WEEKDAY_FORMAT));
}

QString SageSalesFormatter::serverResponseBoxText(const SageMallSalesStatusDto& status)
{
    const bool hasDetail = !status.m_errorDetail.isEmpty();
    switch (shownServerResponseState(status)) {
    case SageMallServerResponseState::Raw:
        return status.m_errorServerResponse;
    case SageMallServerResponseState::Missing:
        return SAGE_UI_ERROR_DETAIL_NO_SERVER_RESPONSE;
    case SageMallServerResponseState::TooLong:
        return withDetailHint(
            status.m_errorServerResponseBytes.has_value()
                ? SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE_TOO_LONG_SIZE_FORMAT.arg(SAGE_SERVER_RESPONSE_PREVIEW_LENGTH)
                      .arg(formatByteSize(*status.m_errorServerResponseBytes))
                : SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE_TOO_LONG_FORMAT.arg(SAGE_SERVER_RESPONSE_PREVIEW_LENGTH),
            SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE_OMITTED_HINT_FORMAT.arg(SAGE_UI_ERROR_DETAIL_DETAIL), hasDetail);
    case SageMallServerResponseState::Combined:
        return withDetailHint(SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE_COMBINED,
                              SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE_OMITTED_HINT_FORMAT.arg(SAGE_UI_ERROR_DETAIL_DETAIL),
                              hasDetail);
    case SageMallServerResponseState::NotApplicable:
        return withDetailHint(SAGE_UI_ERROR_DETAIL_APP_ERROR_FORMAT.arg(SAGE_UI_APP_TITLE),
                              SAGE_UI_ERROR_DETAIL_APP_ERROR_HINT_FORMAT.arg(SAGE_UI_ERROR_DETAIL_DETAIL), hasDetail);
    }
    return SAGE_UI_ERROR_DETAIL_NO_SERVER_RESPONSE;
}

QString SageSalesFormatter::serverResponseReportText(const SageMallSalesStatusDto& status)
{
    switch (shownServerResponseState(status)) {
    case SageMallServerResponseState::Raw:
        return status.m_errorServerResponse;
    case SageMallServerResponseState::Missing:
        return SAGE_UI_ERROR_REPORT_NO_SERVER_RESPONSE;
    case SageMallServerResponseState::TooLong:
        return status.m_errorServerResponseBytes.has_value()
                   ? SAGE_UI_ERROR_REPORT_SERVER_RESPONSE_TOO_LONG_SIZE_FORMAT
                         .arg(formatByteSize(*status.m_errorServerResponseBytes))
                         .arg(SAGE_SERVER_RESPONSE_PREVIEW_LENGTH)
                   : SAGE_UI_ERROR_REPORT_SERVER_RESPONSE_TOO_LONG_FORMAT.arg(SAGE_SERVER_RESPONSE_PREVIEW_LENGTH);
    case SageMallServerResponseState::Combined:
        return SAGE_UI_ERROR_REPORT_SERVER_RESPONSE_COMBINED;
    case SageMallServerResponseState::NotApplicable:
        return SAGE_UI_ERROR_REPORT_APP_ERROR;
    }
    return SAGE_UI_ERROR_REPORT_NO_SERVER_RESPONSE;
}

QString SageSalesFormatter::errorReportText(const QList<SageMallSalesStatusDto>& errorStatuses,
                                            const QString& periodText, const QDateTime& syncTime,
                                            const QString& appVersion)
{
    QStringList blocks;
    blocks.append(SAGE_UI_ERROR_REPORT_TITLE_FORMAT.arg(SAGE_UI_APP_TITLE, SAGE_UI_ERROR_DETAIL_NAME,
                                                        dateTimeLabel(syncTime), appVersion));
    blocks.append(errorReportField(SAGE_UI_ERROR_REPORT_PERIOD, periodText));
    for (const SageMallSalesStatusDto& status : errorStatuses) {
        blocks.append(errorReportMallBlock(status));
    }
    return blocks.join(SAGE_ERROR_REPORT_BLOCK_SEPARATOR);
}

QString SageSalesFormatter::errorReportMallBlock(const SageMallSalesStatusDto& status)
{
    QStringList lines;
    lines.append(SAGE_UI_ERROR_REPORT_MALL_FORMAT.arg(mallName(status.m_mall), mallErrorLabel(status.m_errorKind)));
    lines.append(errorReportField(SAGE_UI_ERROR_DETAIL_CAUSE, status.m_errorCause));
    if (!status.m_errorDetail.isEmpty()) {
        lines.append(errorReportField(SAGE_UI_ERROR_DETAIL_DETAIL, status.m_errorDetail));
    }
    if (!status.m_errorRequest.isEmpty()) {
        lines.append(errorReportField(SAGE_UI_ERROR_DETAIL_REQUEST, status.m_errorRequest));
    }
    if (status.m_lastSuccess.has_value()) {
        lines.append(errorReportField(SAGE_UI_ERROR_DETAIL_LAST_SUCCESS, shortDateTimeLabel(*status.m_lastSuccess)));
    }
    lines.append(SAGE_UI_ERROR_REPORT_FIELD_TITLE_FORMAT.arg(SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE));
    lines.append(serverResponseReportText(status));
    return lines.join(SAGE_ERROR_REPORT_LINE_SEPARATOR);
}

QString SageSalesFormatter::errorReportField(const QString& label, const QString& value)
{
    return SAGE_UI_ERROR_REPORT_FIELD_FORMAT.arg(label, value);
}

SageMallServerResponseState SageSalesFormatter::shownServerResponseState(const SageMallSalesStatusDto& status)
{
    if (status.m_errorServerResponseState == SageMallServerResponseState::Raw &&
        status.m_errorServerResponse.isEmpty()) {
        return SageMallServerResponseState::Missing;
    }
    return status.m_errorServerResponseState;
}

QString SageSalesFormatter::withDetailHint(const QString& note, const QString& detailHint, bool hasDetail)
{
    if (!hasDetail) {
        return note;
    }
    return note + SAGE_ERROR_DETAIL_NOTE_LINE_SEPARATOR + detailHint;
}

QString SageSalesFormatter::formatFixed(double value, int decimals)
{
    return QString::number(value, 'f', decimals);
}

QString SageSalesFormatter::formatExact(double value, int decimals)
{
    const double exactValue = formatFixed(value, decimals).toDouble();
    return QString::number(exactValue, 'f', QLocale::FloatingPointShortest);
}

QString SageSalesFormatter::formatRateAxisValue(double tickValue, int stepDecimals)
{
    const double exactValue = formatFixed(tickValue, stepDecimals).toDouble();
    int decimals = SAGE_SALES_AXIS_RATE_MIN_DECIMALS;
    while (decimals < stepDecimals && formatFixed(exactValue, decimals).toDouble() != exactValue) {
        ++decimals;
    }
    return formatFixed(exactValue, decimals);
}

QString SageSalesFormatter::formatGroupedInteger(double value)
{
    return koreanLocale().toString(static_cast<qint64>(value));
}

QString SageSalesFormatter::emptyRangeCause(const SageSalesPeriodRange& range)
{
    return SAGE_UI_SALES_CAUSE_EMPTY_RANGE_FORMAT.arg(hourLabel(range.startTime()), hourLabel(range.endTime()));
}

QString SageSalesFormatter::excludedStateCounts(const SageMallSalesBoard& board)
{
    QStringList stateCounts;
    for (const SageMallSalesState state : SAGE_SALES_EXCLUDED_STATE_ORDER) {
        if (state == SageMallSalesState::Error) {
            for (const SageMallErrorKind errorKind : SAGE_MALL_ERROR_KIND_ORDER) {
                appendStateCount(board.noDataErrorMallCount(errorKind), mallErrorLabel(errorKind), stateCounts);
            }
            continue;
        }
        SageMallSalesStatusDto status;
        status.m_state = state;
        appendStateCount(board.noDataMallCount(state), mallStateLabel(status), stateCounts);
    }
    return stateCounts.join(SAGE_UI_SALES_NAME_SEPARATOR);
}

void SageSalesFormatter::appendStateCount(int mallCount, const QString& stateLabel, QStringList& outStateCounts)
{
    if (mallCount > SAGE_SALES_MALL_COUNT_NONE) {
        outStateCounts.append(SAGE_UI_SALES_STATE_MALL_COUNT_FORMAT.arg(mallCount).arg(stateLabel));
    }
}
