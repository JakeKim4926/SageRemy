#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QDate>
#include <QTime>

#include <optional>

class SageSalesPeriodRange
{
public:
    static SageSalesPeriodRange fromRecentDays(int dayCount, const QDate& referenceDate);
    static SageSalesPeriodRange fromCustomDays(const QDate& firstDate, const QDate& lastDate);
    static SageSalesPeriodRange fromToday(const QDate& referenceDate, const QTime& startTime, const QTime& currentTime);
    static SageSalesPeriodRange fromTodayHours(const QDate& referenceDate, const QTime& startTime,
                                               const QTime& endTime);

    static QDate customLastDateLimit(const QDate& firstDate);
    static QDate customFirstDateLimit(const QDate& firstDate);
    static QDate customEarliestDate(const QDate& referenceDate);
    static bool isCustomRangeAllowed(const QDate& firstDate, const QDate& lastDate, const QDate& referenceDate);

    SageSalesBinUnit binUnit() const;
    QDate firstDate() const;
    QDate lastDate() const;
    QDate previousFirstDate() const;
    QDate previousLastDate() const;
    QTime startTime() const;
    QTime endTime() const;
    bool isEndCurrentTime() const;
    bool isEmpty() const;
    int dayCount() const;
    SageSalesComparisonScope visitorComparisonScope() const;
    int completedHourCount() const;
    QTime completedHoursEndTime() const;
    std::optional<QTime> firstHourEndTime() const;

private:
    static SageSalesPeriodRange todayRange(const QDate& referenceDate, const QTime& startTime, const QTime& endTime,
                                           bool isEndCurrentTime);

private:
    SageSalesBinUnit m_binUnit = SageSalesBinUnit::Day;
    QDate m_firstDate{};
    QDate m_lastDate{};
    QDate m_previousFirstDate{};
    QDate m_previousLastDate{};
    QTime m_startTime{};
    QTime m_endTime{};
    bool m_isEndCurrentTime = false;
};
