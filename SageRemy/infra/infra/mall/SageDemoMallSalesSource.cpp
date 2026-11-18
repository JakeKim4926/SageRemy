#include "infra/mall/SageDemoMallSalesSource.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallErrorDetail.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QThread>
#include <QTime>
#include <QTimeZone>

#include <algorithm>

namespace {

class SageDemoRandom
{
public:
    explicit SageDemoRandom(qint64 seed)
        : m_state((seed * SAGE_DEMO_RANDOM_SEED_MULTIPLIER) % SAGE_DEMO_RANDOM_MODULUS)
    {
    }

    double next()
    {
        m_state = (m_state * SAGE_DEMO_RANDOM_MULTIPLIER) % SAGE_DEMO_RANDOM_MODULUS;
        return static_cast<double>(m_state - SAGE_DEMO_RANDOM_OFFSET) / SAGE_DEMO_RANDOM_RANGE;
    }

private:
    qint64 m_state = SAGE_DEMO_SEED_NONE;
};

struct SageDemoMallSeries
{
    QList<SageSalesBinDto> m_recentDays{};
    QList<double> m_todayHourNoise{};
    QList<double> m_yesterdayHourNoise{};
    QList<SageSalesBinDto> m_historyDays{};
};

const SageDemoMallProfile& demoProfile(SageMall mall)
{
    for (const SageDemoMallProfile& profile : SAGE_DEMO_MALL_PROFILES) {
        if (profile.m_mall == mall) {
            return profile;
        }
    }
    return SAGE_DEMO_MALL_PROFILES.first();
}

int dayIndexOf(const QDate& referenceDate, const QDate& date)
{
    return SAGE_DEMO_REFERENCE_DAY_INDEX + static_cast<int>(referenceDate.daysTo(date));
}

QDate dateOfIndex(const QDate& referenceDate, int dayIndex)
{
    return referenceDate.addDays(dayIndex - SAGE_DEMO_REFERENCE_DAY_INDEX);
}

double noiseFactor(SageDemoRandom& random, double amplitude)
{
    const double centeredNoise = random.next() - SAGE_DEMO_NOISE_CENTER;
    const double scaledNoise = centeredNoise * amplitude;
    return SAGE_DEMO_FACTOR_ONE + scaledNoise;
}

SageSalesBinDto generateDay(const SageDemoMallProfile& profile, SageDemoRandom& random, int dayIndex, const QDate& date)
{
    const int dayOfWeek = date.dayOfWeek();
    const bool isWeekend = dayOfWeek == Qt::Saturday || dayOfWeek == Qt::Sunday;
    const double weekendFactor = isWeekend ? SAGE_DEMO_FACTOR_ONE + profile.m_weekendChange : SAGE_DEMO_FACTOR_ONE;
    const int trendDayIndex = std::max(dayIndex, SAGE_DEMO_FIRST_DAY_INDEX);
    const double trendOffset = profile.m_trend * (trendDayIndex - SAGE_DEMO_TREND_CENTER_INDEX);
    const double trendFactor = SAGE_DEMO_FACTOR_ONE + trendOffset;
    const double trendVisitors = profile.m_visitors * trendFactor;
    const double weekVisitors = trendVisitors * weekendFactor;

    SageSalesBinDto day;
    day.m_visitors = weekVisitors * noiseFactor(random, SAGE_DEMO_VISITORS_NOISE);
    const double expectedOrders = day.m_visitors * profile.m_conversion;
    day.m_productOrders = expectedOrders * noiseFactor(random, SAGE_DEMO_ORDERS_NOISE);
    const double expectedRevenue = day.m_productOrders * profile.m_averageOrderValue;
    day.m_paidProductAmount = expectedRevenue * noiseFactor(random, SAGE_DEMO_REVENUE_NOISE);
    return day;
}

QList<double> generateHourNoise(SageDemoRandom& random)
{
    QList<double> hourNoise;
    for (int hour = SAGE_FIRST_INDEX; hour < SAGE_DEMO_HOUR_WEIGHTS.size(); ++hour) {
        hourNoise.append(noiseFactor(random, SAGE_DEMO_HOUR_NOISE));
    }
    return hourNoise;
}

SageDemoMallSeries generateSeries(const SageDemoMallProfile& profile, const QDate& referenceDate, int historyDayCount)
{
    SageDemoMallSeries series;
    SageDemoRandom random(profile.m_seed);
    for (int dayIndex = SAGE_DEMO_FIRST_DAY_INDEX; dayIndex <= SAGE_DEMO_REFERENCE_DAY_INDEX; ++dayIndex) {
        series.m_recentDays.append(generateDay(profile, random, dayIndex, dateOfIndex(referenceDate, dayIndex)));
    }
    series.m_todayHourNoise = generateHourNoise(random);
    series.m_yesterdayHourNoise = generateHourNoise(random);

    SageDemoRandom historyRandom(profile.m_seed + SAGE_DEMO_HISTORY_SEED_OFFSET);
    for (int historyIndex = SAGE_FIRST_INDEX; historyIndex < historyDayCount; ++historyIndex) {
        const int dayIndex = SAGE_DEMO_FIRST_DAY_INDEX - historyIndex - SAGE_SALES_ONE_DAY;
        series.m_historyDays.append(
            generateDay(profile, historyRandom, dayIndex, dateOfIndex(referenceDate, dayIndex)));
    }
    return series;
}

const SageSalesBinDto& dayAt(const SageDemoMallSeries& series, int dayIndex)
{
    if (dayIndex >= SAGE_DEMO_FIRST_DAY_INDEX) {
        return series.m_recentDays.at(dayIndex);
    }
    return series.m_historyDays.at(SAGE_DEMO_FIRST_DAY_INDEX - dayIndex - SAGE_SALES_ONE_DAY);
}

QList<SageSalesBinDto> dailyBins(const SageDemoMallSeries& series, const QDate& referenceDate, const QDate& firstDate,
                                 const QDate& lastDate)
{
    QList<SageSalesBinDto> bins;
    for (QDate date = firstDate; date <= lastDate; date = date.addDays(SAGE_SALES_ONE_DAY)) {
        bins.append(dayAt(series, dayIndexOf(referenceDate, date)));
    }
    return bins;
}

QList<SageSalesBinDto> hourBins(const SageSalesBinDto& day, const QList<double>& hourNoise,
                                const SageSalesPeriodRange& range)
{
    double weightSum = SAGE_SALES_EMPTY_VALUE;
    for (const double weight : SAGE_DEMO_HOUR_WEIGHTS) {
        weightSum += weight;
    }
    const QTime endTime = range.endTime();
    const bool isEndCurrentTime = range.isEndCurrentTime();
    const int lastHour = isEndCurrentTime ? endTime.hour() : endTime.hour() - SAGE_SALES_ONE_HOUR;
    const double partialFraction =
        isEndCurrentTime ? std::max(endTime.minute() / SAGE_DEMO_MINUTES_PER_HOUR, SAGE_DEMO_MIN_HOUR_FRACTION)
                         : SAGE_DEMO_FACTOR_ONE;

    QList<SageSalesBinDto> bins;
    for (int hour = range.startTime().hour(); hour <= lastHour; ++hour) {
        const double hourShare = SAGE_DEMO_HOUR_WEIGHTS.at(hour) / weightSum;
        const double fraction = hour == lastHour ? hourShare * partialFraction : hourShare * SAGE_DEMO_FACTOR_ONE;
        SageSalesBinDto bin;
        bin.m_visitors = day.m_visitors * fraction;
        const double hourOrders = day.m_productOrders * fraction;
        bin.m_productOrders = hourOrders * hourNoise.at(hour);
        const double hourRevenue = day.m_paidProductAmount * fraction;
        bin.m_paidProductAmount = hourRevenue * hourNoise.at(hour);
        bins.append(bin);
    }
    return bins;
}

void clearVisitors(QList<SageSalesBinDto>& bins)
{
    for (SageSalesBinDto& bin : bins) {
        bin.m_visitors = SAGE_SALES_EMPTY_VALUE;
    }
}

}

SageDemoMallSalesSource::SageDemoMallSalesSource(const SageMallSettingsRepository& settingsRepository,
                                                 const std::function<QDateTime()>& currentDateTime)
    : m_settingsRepository(settingsRepository)
    , m_currentDateTime(currentDateTime)
{
}

bool SageDemoMallSalesSource::canDeductAllRefunds(SageMall mall) const
{
    Q_UNUSED(mall)
    return true;
}

bool SageDemoMallSalesSource::fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                                             SageMallSalesDto& outSales, SageMallFetchErrorDto& outError) const
{
    outError = SageMallFetchErrorDto{};
    const SageMallDemoState state = m_settingsRepository.demoState(request.m_mall);
    if (state == SageMallDemoState::Unlinked) {
        outError = mallAppError(SAGE_MALL_ERROR_UNLINKED, request.m_mall);
        return false;
    }
    if (state == SageMallDemoState::Loading) {
        waitForCancel(isCanceled);
        outError = mallAppError(SAGE_MALL_ERROR_CANCELED, request.m_mall);
        return false;
    }
    if (!SageMallHttp::waitForInterval(responseDelayMs(request.m_mall), isCanceled)) {
        outError = mallAppError(SAGE_MALL_ERROR_CANCELED, request.m_mall);
        return false;
    }
    if (state == SageMallDemoState::Error) {
        outError.m_cause = SAGE_UI_DEMO_MALL_ERROR_CAUSE;
        outError.m_serverResponseState = SageMallServerResponseState::Missing;
        return false;
    }
    const QDate referenceDate = kstToday();
    if (request.m_range.lastDate() > referenceDate) {
        outError =
            mallAppError(SAGE_MALL_ERROR_FUTURE_DATE,
                         SAGE_MALL_ERROR_DATE_DETAIL_FORMAT.arg(request.m_range.lastDate().toString(Qt::ISODate)));
        return false;
    }

    outSales = demoSalesAt(request, referenceDate);
    return true;
}

SageMallSalesDto SageDemoMallSalesSource::demoSales(const SageSalesRequest& request) const
{
    return demoSalesAt(request, kstToday());
}

int SageDemoMallSalesSource::responseDelayMs(SageMall mall) const
{
    int responseOrder = SAGE_FIRST_INDEX;
    for (const SageMall precedingMall : SAGE_MALLS) {
        if (precedingMall == mall) {
            break;
        }
        if (m_settingsRepository.demoState(precedingMall) != SageMallDemoState::Unlinked) {
            ++responseOrder;
        }
    }
    return SAGE_DEMO_RESPONSE_DELAY_MS + responseOrder * SAGE_DEMO_RESPONSE_STEP_MS;
}

QDate SageDemoMallSalesSource::kstToday() const
{
    return m_currentDateTime().toTimeZone(kstTimeZone()).date();
}

SageMallSalesDto SageDemoMallSalesSource::demoSalesAt(const SageSalesRequest& request, const QDate& referenceDate) const
{
    const SageSalesPeriodRange& range = request.m_range;
    const SageDemoMallProfile& profile = demoProfile(request.m_mall);
    const int earliestDayIndex = dayIndexOf(referenceDate, range.previousFirstDate());
    const int historyDayCount =
        std::max(SAGE_DEMO_HISTORY_DAY_COUNT_NONE, SAGE_DEMO_FIRST_DAY_INDEX - earliestDayIndex);
    const SageDemoMallSeries series = generateSeries(profile, referenceDate, historyDayCount);

    SageMallSalesDto sales;
    sales.m_mall = request.m_mall;
    sales.m_isVisitorsProvided = profile.m_isVisitorsProvided;
    if (range.binUnit() == SageSalesBinUnit::Hour) {
        const SageSalesBinDto& currentDay = dayAt(series, dayIndexOf(referenceDate, range.firstDate()));
        const SageSalesBinDto& previousDay = dayAt(series, dayIndexOf(referenceDate, range.previousFirstDate()));
        sales.m_currentBins = hourBins(currentDay, series.m_todayHourNoise, range);
        sales.m_previousBins = hourBins(previousDay, series.m_yesterdayHourNoise, range);
    } else {
        sales.m_currentBins = dailyBins(series, referenceDate, range.firstDate(), range.lastDate());
        sales.m_previousBins = dailyBins(series, referenceDate, range.previousFirstDate(), range.previousLastDate());
    }

    if (!profile.m_isVisitorsProvided) {
        clearVisitors(sales.m_currentBins);
        clearVisitors(sales.m_previousBins);
    }
    return sales;
}

void SageDemoMallSalesSource::waitForCancel(const std::function<bool()>& isCanceled)
{
    while (!isCanceled()) {
        QThread::msleep(SAGE_MALL_CANCEL_POLL_MS);
    }
}
