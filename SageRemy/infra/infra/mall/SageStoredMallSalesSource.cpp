#include "infra/mall/SageStoredMallSalesSource.h"

#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "infra/db/SageMallSalesRepository.h"
#include "infra/mall/ISageMallHourlySalesSource.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageMallDefine.h"

#include <QTime>
#include <QTimeZone>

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

QList<QDate> dayDates(const QList<SageSalesDayDto>& days)
{
    QList<QDate> dates;
    for (const SageSalesDayDto& day : days) {
        dates.append(day.m_date);
    }
    return dates;
}

bool hasRequestedDays(const SageHourlySalesRequest& request, const QList<SageSalesDayDto>& days, QString& outError)
{
    const QString mallSection = mallSectionName(request.m_mall);
    if (dayDates(days) != datesBetween(request.m_firstDate, request.m_lastDate)) {
        outError =
            SAGE_MALL_ERROR_RUN_DATES
                .arg(mallSection, request.m_firstDate.toString(Qt::ISODate), request.m_lastDate.toString(Qt::ISODate))
                .arg(days.size());
        return false;
    }
    for (const SageSalesDayDto& day : days) {
        if (day.m_hourBins.size() != SAGE_SALES_HOURS_PER_DAY) {
            outError = SAGE_MALL_ERROR_DAY_HOUR_BIN_COUNT.arg(SAGE_SALES_HOURS_PER_DAY)
                           .arg(mallSection, day.m_date.toString(Qt::ISODate))
                           .arg(day.m_hourBins.size());
            return false;
        }
    }
    return true;
}

bool fetchRequestedDays(const ISageMallHourlySalesSource& mallSource, const SageHourlySalesRequest& request,
                        const std::function<bool()>& isCanceled, QList<SageSalesDayDto>& outDays,
                        SageMallErrorKind& outErrorKind, QString& outError)
{
    if (!mallSource.fetchHourlySales(request, isCanceled, outDays, outErrorKind, outError)) {
        return false;
    }
    return hasRequestedDays(request, outDays, outError);
}

QList<SageHourlySalesRequest> runsOfDates(SageMall mall, const QList<QDate>& dates, const QDateTime& until)
{
    QList<SageHourlySalesRequest> runs;
    for (const QDate& date : dates) {
        if (!runs.isEmpty() && runs.constLast().m_lastDate.addDays(SAGE_SALES_ONE_DAY) == date) {
            runs.last().m_lastDate = date;
            continue;
        }
        SageHourlySalesRequest run;
        run.m_mall = mall;
        run.m_firstDate = date;
        run.m_lastDate = date;
        run.m_until = until;
        runs.append(run);
    }
    return runs;
}

QList<SageHourlySalesRequest> dueRuns(SageMall mall, const QList<QDate>& dates,
                                      const QMap<QDate, SageSalesDayDto>& storedDays, const QDate& today,
                                      const QDateTime& until)
{
    const QDate refetchFirstDate = today.addDays(SAGE_SALES_ONE_DAY - SAGE_SALES_REFUND_CHANGEABLE_RECENT_DAYS);
    QList<QDate> dueDates;
    for (const QDate& date : dates) {
        if (!storedDays.contains(date) || date >= refetchFirstDate) {
            dueDates.append(date);
        }
    }
    return runsOfDates(mall, dueDates, until);
}

QList<SageHourlySalesRequest> visitorsMissingRuns(SageMall mall, const QList<QDate>& dates,
                                                  const QMap<QDate, SageSalesDayDto>& storedDays,
                                                  const QList<SageSalesDayDto>& fetchedDays, const QDateTime& until)
{
    const QList<QDate> fetchedDates = dayDates(fetchedDays);
    QList<QDate> missingDates;
    for (const QDate& date : dates) {
        if (storedDays.contains(date) && !storedDays.value(date).m_isVisitorsProvided && !fetchedDates.contains(date)) {
            missingDates.append(date);
        }
    }
    return runsOfDates(mall, missingDates, until);
}

bool fetchRuns(const ISageMallHourlySalesSource& mallSource, const QList<SageHourlySalesRequest>& runs,
               const std::function<bool()>& isCanceled, QList<SageSalesDayDto>& outDays,
               SageMallErrorKind& outErrorKind, QString& outError)
{
    for (const SageHourlySalesRequest& run : runs) {
        QList<SageSalesDayDto> runDays;
        if (!fetchRequestedDays(mallSource, run, isCanceled, runDays, outErrorKind, outError)) {
            return false;
        }
        outDays.append(runDays);
    }
    return true;
}

QDateTime previousDayUntil(const SageSalesPeriodRange& range, const QDateTime& until)
{
    if (!range.isEndCurrentTime()) {
        return until;
    }
    return until.toTimeZone(kstTimeZone()).addDays(-SAGE_SALES_ONE_DAY);
}

QList<SageSalesBinDto> todayHourBins(const QList<SageSalesBinDto>& dayHourBins, const SageSalesPeriodRange& range)
{
    const QTime endTime = range.endTime();
    const int lastHour = range.isEndCurrentTime() ? endTime.hour() : endTime.hour() - SAGE_SALES_ONE_HOUR;
    QList<SageSalesBinDto> bins;
    for (int hour = range.startTime().hour(); hour <= lastHour; ++hour) {
        bins.append(dayHourBins.at(hour));
    }
    return bins;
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

bool SageStoredMallSalesSource::canDeductAllRefunds(SageMall mall) const
{
    Q_UNUSED(mall)
    return m_mallSource.canDeductAllRefunds();
}

bool SageStoredMallSalesSource::fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                                               SageMallSalesDto& outSales, SageMallErrorKind& outErrorKind,
                                               QString& outError) const
{
    outErrorKind = SageMallErrorKind::Connection;
    const SageSalesPeriodRange& range = request.m_range;
    const QDateTime now = m_currentDateTime();
    const QDateTime until = now.addSecs(-SAGE_MALL_SALES_END_MARGIN_SECONDS);
    if (range.binUnit() == SageSalesBinUnit::Hour) {
        return fetchToday(request, until, isCanceled, outSales, outErrorKind, outError);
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

    const QDate today = now.date();
    const QList<QDate> dates = requestedDates(range);
    QList<SageSalesDayDto> fetchedDays;
    SageMallErrorKind fetchErrorKind = SageMallErrorKind::Connection;
    QString fetchError;
    const bool isFetched =
        fetchDueDays(request.m_mall, dates, days, today, until, isCanceled, fetchedDays, fetchErrorKind, fetchError);
    if (!m_repository.saveDays(request.m_mall, completedDays(fetchedDays, today), outError)) {
        return false;
    }
    if (!isFetched) {
        outErrorKind = fetchErrorKind;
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

bool SageStoredMallSalesSource::fetchToday(const SageSalesRequest& request, const QDateTime& until,
                                           const std::function<bool()>& isCanceled, SageMallSalesDto& outSales,
                                           SageMallErrorKind& outErrorKind, QString& outError) const
{
    const SageSalesPeriodRange& range = request.m_range;
    SageSalesDayDto previousDay;
    if (!fetchDay(request.m_mall, range.previousFirstDate(), previousDayUntil(range, until), isCanceled, previousDay,
                  outErrorKind, outError)) {
        return false;
    }
    SageSalesDayDto currentDay;
    if (!fetchDay(request.m_mall, range.firstDate(), until, isCanceled, currentDay, outErrorKind, outError)) {
        return false;
    }

    SageMallSalesDto sales;
    sales.m_mall = request.m_mall;
    sales.m_currentBins = todayHourBins(currentDay.m_hourBins, range);
    sales.m_previousBins = todayHourBins(previousDay.m_hourBins, range);
    sales.m_isVisitorsProvided = currentDay.m_isVisitorsProvided && previousDay.m_isVisitorsProvided;
    outSales = sales;
    return true;
}

bool SageStoredMallSalesSource::fetchDay(SageMall mall, const QDate& date, const QDateTime& until,
                                         const std::function<bool()>& isCanceled, SageSalesDayDto& outDay,
                                         SageMallErrorKind& outErrorKind, QString& outError) const
{
    SageHourlySalesRequest dayRequest;
    dayRequest.m_mall = mall;
    dayRequest.m_firstDate = date;
    dayRequest.m_lastDate = date;
    dayRequest.m_until = until;
    QList<SageSalesDayDto> days;
    if (!fetchRequestedDays(m_mallSource, dayRequest, isCanceled, days, outErrorKind, outError)) {
        return false;
    }
    outDay = days.constFirst();
    return true;
}

bool SageStoredMallSalesSource::fetchDueDays(SageMall mall, const QList<QDate>& dates,
                                             const QMap<QDate, SageSalesDayDto>& storedDays, const QDate& today,
                                             const QDateTime& until, const std::function<bool()>& isCanceled,
                                             QList<SageSalesDayDto>& outDays, SageMallErrorKind& outErrorKind,
                                             QString& outError) const
{
    outDays.clear();
    if (!fetchRuns(m_mallSource, dueRuns(mall, dates, storedDays, today, until), isCanceled, outDays, outErrorKind,
                   outError)) {
        return false;
    }
    if (!m_mallSource.canProvideVisitors()) {
        return true;
    }
    return fetchRuns(m_mallSource, visitorsMissingRuns(mall, dates, storedDays, outDays, until), isCanceled, outDays,
                     outErrorKind, outError);
}
