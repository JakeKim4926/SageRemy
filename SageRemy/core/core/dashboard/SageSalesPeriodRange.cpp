#include "core/dashboard/SageSalesPeriodRange.h"

SageSalesPeriodRange SageSalesPeriodRange::fromRecentDays(int dayCount, const QDate& referenceDate)
{
    const QDate lastDate = referenceDate.addDays(-SAGE_SALES_ONE_DAY);
    return fromCustomDays(lastDate.addDays(SAGE_SALES_ONE_DAY - dayCount), lastDate);
}

SageSalesPeriodRange SageSalesPeriodRange::fromCustomDays(const QDate& firstDate, const QDate& lastDate)
{
    const qint64 dayCount = firstDate.daysTo(lastDate) + SAGE_SALES_ONE_DAY;

    SageSalesPeriodRange range;
    range.m_binUnit = SageSalesBinUnit::Day;
    range.m_firstDate = firstDate;
    range.m_lastDate = lastDate;
    range.m_previousFirstDate = firstDate.addDays(-dayCount);
    range.m_previousLastDate = firstDate.addDays(-SAGE_SALES_ONE_DAY);
    return range;
}

SageSalesPeriodRange SageSalesPeriodRange::fromToday(const QDate& referenceDate, const QTime& startTime,
                                                     const QTime& currentTime)
{
    return todayRange(referenceDate, startTime, currentTime, true);
}

SageSalesPeriodRange SageSalesPeriodRange::fromTodayHours(const QDate& referenceDate, const QTime& startTime,
                                                          const QTime& endTime)
{
    return todayRange(referenceDate, startTime, endTime, false);
}

SageSalesPeriodRange SageSalesPeriodRange::todayRange(const QDate& referenceDate, const QTime& startTime,
                                                      const QTime& endTime, bool isEndCurrentTime)
{
    const QDate previousDate = referenceDate.addDays(-SAGE_SALES_ONE_DAY);

    SageSalesPeriodRange range;
    range.m_binUnit = SageSalesBinUnit::Hour;
    range.m_firstDate = referenceDate;
    range.m_lastDate = referenceDate;
    range.m_previousFirstDate = previousDate;
    range.m_previousLastDate = previousDate;
    range.m_startTime = startTime;
    range.m_endTime = endTime;
    range.m_isEndCurrentTime = isEndCurrentTime;
    return range;
}

QDate SageSalesPeriodRange::customLastDateLimit(const QDate& firstDate)
{
    const QDate monthStart(firstDate.year() + SAGE_CUSTOM_PERIOD_LIMIT_YEARS, firstDate.month(),
                           SAGE_SALES_MONTH_FIRST_DAY);
    return monthStart.addDays(firstDate.day() - SAGE_SALES_MONTH_FIRST_DAY - SAGE_SALES_ONE_DAY);
}

QDate SageSalesPeriodRange::customFirstDateLimit(const QDate& firstDate)
{
    const QDate monthStart(firstDate.year() - SAGE_CUSTOM_PERIOD_LIMIT_YEARS, firstDate.month(),
                           SAGE_SALES_MONTH_FIRST_DAY);
    return monthStart.addDays(firstDate.day());
}

QDate SageSalesPeriodRange::customEarliestDate(const QDate& referenceDate)
{
    return QDate(referenceDate.year() - SAGE_CUSTOM_PERIOD_HISTORY_YEARS, SAGE_SALES_YEAR_FIRST_MONTH,
                 SAGE_SALES_MONTH_FIRST_DAY);
}

bool SageSalesPeriodRange::isCustomRangeAllowed(const QDate& firstDate, const QDate& lastDate,
                                                const QDate& referenceDate)
{
    if (!firstDate.isValid() || !lastDate.isValid()) {
        return false;
    }
    if (lastDate < firstDate || lastDate > referenceDate || firstDate < customEarliestDate(referenceDate)) {
        return false;
    }
    return lastDate <= customLastDateLimit(firstDate);
}

SageSalesBinUnit SageSalesPeriodRange::binUnit() const
{
    return m_binUnit;
}

QDate SageSalesPeriodRange::firstDate() const
{
    return m_firstDate;
}

QDate SageSalesPeriodRange::lastDate() const
{
    return m_lastDate;
}

QDate SageSalesPeriodRange::previousFirstDate() const
{
    return m_previousFirstDate;
}

QDate SageSalesPeriodRange::previousLastDate() const
{
    return m_previousLastDate;
}

QTime SageSalesPeriodRange::startTime() const
{
    return m_startTime;
}

QTime SageSalesPeriodRange::endTime() const
{
    return m_endTime;
}

bool SageSalesPeriodRange::isEndCurrentTime() const
{
    return m_isEndCurrentTime;
}

bool SageSalesPeriodRange::isEmpty() const
{
    return m_binUnit == SageSalesBinUnit::Hour && m_startTime >= m_endTime;
}

int SageSalesPeriodRange::dayCount() const
{
    return static_cast<int>(m_firstDate.daysTo(m_lastDate)) + SAGE_SALES_ONE_DAY;
}

SageSalesComparisonScope SageSalesPeriodRange::visitorComparisonScope() const
{
    if (m_binUnit != SageSalesBinUnit::Hour || !m_isEndCurrentTime || isEmpty() ||
        m_endTime.minute() == SAGE_SALES_HOUR_START_MINUTE) {
        return SageSalesComparisonScope::WholeRange;
    }
    if (completedHourCount() == SAGE_SALES_BIN_COUNT_NONE) {
        return SageSalesComparisonScope::NoCompletedHour;
    }
    return SageSalesComparisonScope::CompletedHours;
}

int SageSalesPeriodRange::completedHourCount() const
{
    return m_endTime.hour() - m_startTime.hour();
}

QTime SageSalesPeriodRange::completedHoursEndTime() const
{
    return {m_endTime.hour(), SAGE_SALES_HOUR_START_MINUTE};
}

std::optional<QTime> SageSalesPeriodRange::firstHourEndTime() const
{
    const int endHour = m_startTime.hour() + SAGE_SALES_ONE_HOUR;
    if (endHour > SAGE_SALES_LAST_HOUR) {
        return std::nullopt;
    }
    return QTime(endHour, SAGE_SALES_HOUR_START_MINUTE);
}
