#include "infra/mall/SageStoredMallSalesSource.h"

#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "infra/db/SageMallSalesRepository.h"
#include "infra/mall/ISageMallHourlySalesSource.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageMallDefine.h"

#include <utility>

namespace {

QList<QDate> datesBetween(const QDate& firstDate, const QDate& lastDate)
{
    QList<QDate> dates;
    for (QDate date = firstDate; date <= lastDate; date = date.addDays(SAGE_SALES_ONE_DAY)) {
        dates.append(date);
    }
    return dates;
}

QList<QDate> requestedDates(const SageSalesPeriodRange& range)
{
    return datesBetween(range.previousFirstDate(), range.previousLastDate()) +
           datesBetween(range.firstDate(), range.lastDate());
}

QList<SageHourlySalesRequest> dueRuns(SageMall mall, const QList<QDate>& dates,
                                      const QMap<QDate, SageSalesDayDto>& storedDays, const QDate& today)
{
    const QDate refetchFirstDate = today.addDays(SAGE_SALES_ONE_DAY - SAGE_SALES_REFUND_CHANGEABLE_RECENT_DAYS);
    QList<SageHourlySalesRequest> runs;
    for (const QDate& date : dates) {
        if (storedDays.contains(date) && date < refetchFirstDate) {
            continue;
        }
        if (!runs.isEmpty() && runs.constLast().m_lastDate.addDays(SAGE_SALES_ONE_DAY) == date) {
            runs.last().m_lastDate = date;
            continue;
        }
        SageHourlySalesRequest run;
        run.m_mall = mall;
        run.m_firstDate = date;
        run.m_lastDate = date;
        runs.append(run);
    }
    return runs;
}

QList<SageSalesDayDto> completedDays(const QList<SageSalesDayDto>& days, const QDate& today)
{
    QList<SageSalesDayDto> completed;
    for (const SageSalesDayDto& day : days) {
        if (day.m_date < today) {
            completed.append(day);
        }
    }
    return completed;
}

SageSalesBinDto daySum(const SageSalesDayDto& day)
{
    SageSalesBinDto sum;
    for (const SageSalesBinDto& hour : day.m_hourBins) {
        sum.m_visitors += hour.m_visitors;
        sum.m_productOrders += hour.m_productOrders;
        sum.m_refundedProductOrders += hour.m_refundedProductOrders;
        sum.m_paidProductAmount += hour.m_paidProductAmount;
        sum.m_refundedProductAmount += hour.m_refundedProductAmount;
        sum.m_shippingFee += hour.m_shippingFee;
    }
    return sum;
}

QList<SageSalesBinDto> dayBins(const QMap<QDate, SageSalesDayDto>& days, const QDate& firstDate, const QDate& lastDate)
{
    QList<SageSalesBinDto> bins;
    for (QDate date = firstDate; date <= lastDate; date = date.addDays(SAGE_SALES_ONE_DAY)) {
        bins.append(daySum(days.value(date)));
    }
    return bins;
}

bool isVisitorsProvided(const QMap<QDate, SageSalesDayDto>& days, const QList<QDate>& dates)
{
    for (const QDate& date : dates) {
        if (!days.value(date).m_isVisitorsProvided) {
            return false;
        }
    }
    return true;
}

}

SageStoredMallSalesSource::SageStoredMallSalesSource(const ISageMallHourlySalesSource& mallSource,
                                                     const SageMallSalesRepository& repository,
                                                     const std::function<QDateTime()>& currentDateTime)
    : m_mallSource(mallSource)
    , m_repository(repository)
    , m_currentDateTime(currentDateTime)
{
}

bool SageStoredMallSalesSource::fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                                               SageMallSalesDto& outSales, QString& outError) const
{
    const SageSalesPeriodRange& range = request.m_range;
    if (range.binUnit() == SageSalesBinUnit::Hour) {
        return m_mallSource.fetchMallSales(request, isCanceled, outSales, outError);
    }

    QList<SageSalesDayDto> storedDayList;
    if (!m_repository.selectDays(request.m_mall, range.previousFirstDate(), range.lastDate(), storedDayList,
                                 outError)) {
        return false;
    }
    QMap<QDate, SageSalesDayDto> days;
    for (const SageSalesDayDto& day : std::as_const(storedDayList)) {
        days.insert(day.m_date, day);
    }

    const QDate today = m_currentDateTime().date();
    const QList<QDate> dates = requestedDates(range);
    QList<SageSalesDayDto> fetchedDays;
    QString fetchError;
    const bool isFetched = fetchDueDays(request.m_mall, dates, days, today, isCanceled, fetchedDays, fetchError);
    if (!m_repository.saveDays(request.m_mall, completedDays(fetchedDays, today), outError)) {
        return false;
    }
    if (!isFetched) {
        outError = fetchError;
        return false;
    }
    if (isCanceled()) {
        outError = SAGE_MALL_ERROR_CANCELED.arg(mallSectionName(request.m_mall));
        return false;
    }
    for (const SageSalesDayDto& day : std::as_const(fetchedDays)) {
        days.insert(day.m_date, day);
    }

    SageMallSalesDto sales;
    sales.m_mall = request.m_mall;
    sales.m_currentBins = dayBins(days, range.firstDate(), range.lastDate());
    sales.m_previousBins = dayBins(days, range.previousFirstDate(), range.previousLastDate());
    sales.m_isVisitorsProvided = isVisitorsProvided(days, dates);
    outSales = sales;
    return true;
}

bool SageStoredMallSalesSource::fetchDueDays(SageMall mall, const QList<QDate>& dates,
                                             const QMap<QDate, SageSalesDayDto>& storedDays, const QDate& today,
                                             const std::function<bool()>& isCanceled, QList<SageSalesDayDto>& outDays,
                                             QString& outError) const
{
    outDays.clear();
    const QList<SageHourlySalesRequest> runs = dueRuns(mall, dates, storedDays, today);
    for (const SageHourlySalesRequest& run : runs) {
        QList<SageSalesDayDto> runDays;
        if (!m_mallSource.fetchHourlySales(run, isCanceled, runDays, outError)) {
            return false;
        }
        outDays.append(runDays);
    }
    return true;
}
