#pragma once

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QTimeZone>

#include <algorithm>

struct SageHourlySalesRequest
{
    SageMall m_mall = SageMall::Naver;
    QDate m_firstDate{};
    QDate m_lastDate{};
    QDateTime m_until{};
};

inline QDateTime dayWindowEnd(const QDate& date, const QDateTime& until)
{
    const QTimeZone kstZone = kstTimeZone();
    return std::min(date.endOfDay(kstZone), until.toTimeZone(kstZone));
}

inline SageSalesDayDto emptySalesDay(const QDate& date)
{
    SageSalesDayDto day;
    day.m_date = date;
    day.m_hourBins = QList<SageSalesBinDto>(SAGE_SALES_HOURS_PER_DAY);
    day.m_isVisitorsProvided = false;
    return day;
}

inline QList<SageSalesDayDto> emptySalesDays(const QDate& firstDate, const QDate& lastDate)
{
    QList<SageSalesDayDto> days;
    for (QDate date = firstDate; date <= lastDate; date = date.addDays(SAGE_SALES_ONE_DAY)) {
        days.append(emptySalesDay(date));
    }
    return days;
}

inline qsizetype salesDayIndex(const QList<SageSalesDayDto>& days, const QDate& date)
{
    if (days.isEmpty() || !date.isValid()) {
        return SAGE_INDEX_NONE;
    }
    const qint64 index = days.constFirst().m_date.daysTo(date);
    if (index < SAGE_FIRST_INDEX || index >= days.size()) {
        return SAGE_INDEX_NONE;
    }
    return index;
}

inline double refundedQuantityRatio(double refundedQuantity, double quantity)
{
    if (quantity == SAGE_MALL_NO_QUANTITY) {
        return refundedQuantity > quantity ? SAGE_MALL_FULL_REFUND_RATIO : SAGE_MALL_NO_REFUND_RATIO;
    }
    return refundedQuantity / quantity;
}
