#include "infra/mall/SageStoredMallSalesSource.h"

#include "SageTestMallFile.h"
#include "SageTestMallSales.h"
#include "SageTestTimeZone.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesRequest.h"
#include "infra/db/SageDbConfig.h"
#include "infra/db/SageMallSalesRepository.h"
#include "infra/db/SageSchemaInitializer.h"
#include "infra/mall/ISageMallHourlySalesSource.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QList>
#include <QObject>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>
#include <QTimeZone>

#include <functional>
#include <utility>

using SageTestMallFile::SAGE_TEST_READ_ONLY_PERMISSIONS;
using SageTestMallFile::SAGE_TEST_WRITE_PERMISSIONS;
using SageTestMallSales::causeThenDetail;
using SageTestMallSales::notCanceled;

namespace {

const QDate SAGE_TEST_TODAY(2026, 10, 20);
const QString SAGE_TEST_FETCH_ERROR = QStringLiteral("가짜 몰 요청 실패");
const QString SAGE_TEST_CANCEL_ERROR = QStringLiteral("가짜 몰 요청 취소");

SageSalesDayDto hourlyDay(const QDate& date, bool isVisitorsProvided)
{
    SageSalesDayDto day;
    day.m_date = date;
    day.m_isVisitorsProvided = isVisitorsProvided;
    for (int hour = 0; hour < 24; ++hour) {
        SageSalesBinDto bin;
        bin.m_paidProductAmount = date.day() * 10000.0 + hour * 100.0;
        bin.m_refundedProductAmount = hour;
        bin.m_shippingFee = 10.0;
        bin.m_productOrders = 1.0 + hour % 3;
        bin.m_refundedProductOrders = hour % 2;
        bin.m_visitors = isVisitorsProvided ? 50.0 + hour : 0.0;
        day.m_hourBins.append(bin);
    }
    return day;
}

class SageTestHourlySalesSource final : public ISageMallHourlySalesSource
{
public:
    bool canProvideVisitors() const override
    {
        return m_canProvideVisitors;
    }

    bool canDeductAllRefunds() const override
    {
        return m_canDeductAllRefunds;
    }

    bool fetchHourlySales(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                          QList<SageSalesDayDto>& outDays, SageMallFetchErrorDto& outError) const override
    {
        outError = SageMallFetchErrorDto{};
        if (isCanceled()) {
            outError.m_cause = SAGE_TEST_CANCEL_ERROR;
            return false;
        }
        m_requests.append(request);
        if (m_requests.size() == m_failingRequestNumber) {
            outError.m_kind = m_failingErrorKind;
            outError.m_cause = SAGE_TEST_FETCH_ERROR;
            outError.m_serverResponse = m_failingServerResponse;
            return false;
        }
        outDays.clear();
        for (QDate date = request.m_firstDate; date <= request.m_lastDate; date = date.addDays(1)) {
            outDays.append(hourlyDay(date, m_isVisitorsProvided));
        }
        if (m_requests.size() == m_shortDayRequestNumber) {
            for (SageSalesDayDto& day : outDays) {
                day.m_hourBins.removeLast();
            }
        }
        if (m_requests.size() == m_emptyDaysRequestNumber) {
            outDays.clear();
        }
        if (m_requests.size() == m_extraDayRequestNumber) {
            outDays.append(hourlyDay(request.m_lastDate.addDays(1), m_isVisitorsProvided));
        }
        if (m_requests.size() == m_missingLastDayRequestNumber) {
            outDays.removeLast();
        }
        if (m_requests.size() == m_wrongLastDateRequestNumber) {
            outDays.last().m_date = request.m_lastDate.addDays(1);
        }
        return true;
    }

    QList<SageHourlySalesRequest> requests() const
    {
        return m_requests;
    }

    void setFailingRequestNumber(int requestNumber)
    {
        m_failingRequestNumber = requestNumber;
    }

    void setFailingErrorKind(SageMallErrorKind errorKind)
    {
        m_failingErrorKind = errorKind;
    }

    void setFailingServerResponse(const QString& serverResponse)
    {
        m_failingServerResponse = serverResponse;
    }

    void setCanDeductAllRefunds(bool canDeductAllRefunds)
    {
        m_canDeductAllRefunds = canDeductAllRefunds;
    }

    void setShortDayRequestNumber(int requestNumber)
    {
        m_shortDayRequestNumber = requestNumber;
    }

    void setEmptyDaysRequestNumber(int requestNumber)
    {
        m_emptyDaysRequestNumber = requestNumber;
    }

    void setExtraDayRequestNumber(int requestNumber)
    {
        m_extraDayRequestNumber = requestNumber;
    }

    void setMissingLastDayRequestNumber(int requestNumber)
    {
        m_missingLastDayRequestNumber = requestNumber;
    }

    void setWrongLastDateRequestNumber(int requestNumber)
    {
        m_wrongLastDateRequestNumber = requestNumber;
    }

    void setVisitorsProvided(bool isVisitorsProvided)
    {
        m_isVisitorsProvided = isVisitorsProvided;
    }

    void setCanProvideVisitors(bool canProvideVisitors)
    {
        m_canProvideVisitors = canProvideVisitors;
    }

private:
    mutable QList<SageHourlySalesRequest> m_requests{};
    int m_failingRequestNumber = 0;
    int m_shortDayRequestNumber = 0;
    int m_emptyDaysRequestNumber = 0;
    int m_extraDayRequestNumber = 0;
    int m_missingLastDayRequestNumber = 0;
    int m_wrongLastDateRequestNumber = 0;
    bool m_isVisitorsProvided = true;
    bool m_canProvideVisitors = true;
    bool m_canDeductAllRefunds = true;
    SageMallErrorKind m_failingErrorKind = SageMallErrorKind::Connection;
    QString m_failingServerResponse{};
};

SageSalesRequest makeRequest(const SageSalesPeriodRange& range)
{
    SageSalesRequest request;
    request.m_mall = SageMall::Cafe24;
    request.m_range = range;
    return request;
}

std::function<QDateTime()> clockAt(const QDateTime& now)
{
    return [now]() { return now; };
}

}

class SageStoredMallSalesSourceTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup() const;
    void storedRangeIsDrawnWithoutMallRequests();
    void dayBinsAreSumsOfHourBins();
    void recentSevenDaysAndTodayAreRequestedAgain();
    void todayIsNotStored();
    void kstTodayIsNotStoredInAnyProcessTimeZone_data();
    void kstTodayIsNotStoredInAnyProcessTimeZone();
    void eachUnstoredGapIsOneRequest();
    void failedRunIsDroppedAndFinishedRunsAreStored();
    void canceledRunIsDroppedAndFinishedRunsAreStored();
    void canceledAfterLastRunStoresFetchedDays();
    void saveErrorWinsWhenFetchAndSaveBothFail();
    void failedRunKeepsMallErrorKind();
    void todayRangeKeepsMallErrorKind();
    void failedRunKeepsMallServerResponse();
    void refundDeductionFollowsMallSource();
    void dayRunFailsWhenMallSourceDoesNotReturnEachRequestedDay_data();
    void dayRunFailsWhenMallSourceDoesNotReturnEachRequestedDay();
    void visitorsNotProvidedIsRestoredFromStoreWhenMallCannotProvideVisitors();
    void visitorsMissingStoredDaysAreRequestedAfterDueDaysWhenMallCanProvideVisitors();
    void visitorsMissingStoredDaysAreRequestedWithoutDueDaysWhenMallCanProvideVisitors();
    void visitorsMissingStoredDaysAreRequestedEveryTimeWhileVisitorsAreNotProvided();
    void visitorsMissingStoredDaysAreNotRequestedWhenMallCannotProvideVisitors();
    void visitorsMissingDaysFetchedInThisRunAreNotRequestedAgain();
    void dayRangeRequestsUntilFiveSecondsBeforeNow();
    void todayRangeRequestsPreviousDayUntilSameTimeOneDayEarlier();
    void todayRangeKeepsHoursUpToCurrentHour();
    void todayHoursRangeKeepsWholeHoursBeforeEndHour();
    void todayHoursRangeRequestsPreviousDayWithSameUntil();
    void todayRangeRightAfterMidnightRequestsUntilBeforeToday();
    void todayRangeIsNotStored();
    void todayRangeFailsWhenMallSourceDoesNotReturnOneFullDay_data();
    void todayRangeFailsWhenMallSourceDoesNotReturnOneFullDay();

private:
    QTemporaryDir m_temporaryDirectory{};
    SageDbConfig m_config{};
};

void SageStoredMallSalesSourceTest::init()
{
    QVERIFY(m_temporaryDirectory.isValid());
    m_config.m_databasePath = m_temporaryDirectory.filePath(
        QStringLiteral("%1-%2.db")
            .arg(QString::fromLatin1(QTest::currentTestFunction()), QString::fromLatin1(QTest::currentDataTag())));
    QString error;
    QVERIFY2(SageSchemaInitializer(m_config).prepare(error), qPrintable(error));
}

void SageStoredMallSalesSourceTest::cleanup() const
{
    QVERIFY(QFile::setPermissions(m_config.m_databasePath,
                                  QFile::permissions(m_config.m_databasePath) | SAGE_TEST_WRITE_PERMISSIONS));
}

void SageStoredMallSalesSourceTest::storedRangeIsDrawnWithoutMallRequests()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4)));
    SageMallSalesDto firstSales;
    SageMallSalesDto secondSales;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchMallSales(request, notCanceled(), firstSales, error), qPrintable(error.m_cause));
    QCOMPARE(mallSource.requests().size(), 1);
    QCOMPARE(mallSource.requests().at(0).m_firstDate, QDate(2026, 9, 1));
    QCOMPARE(mallSource.requests().at(0).m_lastDate, QDate(2026, 9, 4));

    QVERIFY2(source.fetchMallSales(request, notCanceled(), secondSales, error), qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 1);
    QCOMPARE(secondSales.m_mall, SageMall::Cafe24);
    QCOMPARE(secondSales.m_currentBins.size(), 2);
    QCOMPARE(secondSales.m_previousBins.size(), 2);
    for (int index = 0; index < 2; ++index) {
        QCOMPARE(secondSales.m_currentBins.at(index).m_paidProductAmount,
                 firstSales.m_currentBins.at(index).m_paidProductAmount);
        QCOMPARE(secondSales.m_previousBins.at(index).m_paidProductAmount,
                 firstSales.m_previousBins.at(index).m_paidProductAmount);
    }
}

void SageStoredMallSalesSourceTest::dayBinsAreSumsOfHourBins()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4)));
    SageMallFetchErrorDto error;

    for (int pass = 0; pass < 2; ++pass) {
        SageMallSalesDto sales;
        QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error.m_cause));

        const SageSalesBinDto& day = sales.m_currentBins.at(0);
        QCOMPARE(day.m_paidProductAmount, 747600.0);
        QCOMPARE(day.m_refundedProductAmount, 276.0);
        QCOMPARE(day.m_shippingFee, 240.0);
        QCOMPARE(day.m_productOrders, 48.0);
        QCOMPARE(day.m_refundedProductOrders, 12.0);
        QCOMPARE(day.m_visitors, 1476.0);
        QCOMPARE(sales.m_previousBins.at(0).m_paidProductAmount, 267600.0);
        QVERIFY(sales.m_isVisitorsProvided);
    }
    QCOMPARE(mallSource.requests().size(), 1);
}

void SageStoredMallSalesSourceTest::recentSevenDaysAndTodayAreRequestedAgain()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 10, 10), SAGE_TEST_TODAY));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error.m_cause));
    QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 2);
    QCOMPARE(mallSource.requests().at(0).m_firstDate, QDate(2026, 9, 29));
    QCOMPARE(mallSource.requests().at(0).m_lastDate, SAGE_TEST_TODAY);
    QCOMPARE(mallSource.requests().at(1).m_firstDate, QDate(2026, 10, 14));
    QCOMPARE(mallSource.requests().at(1).m_lastDate, SAGE_TEST_TODAY);
}

void SageStoredMallSalesSourceTest::todayIsNotStored()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 10, 19), SAGE_TEST_TODAY)),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 10, 17), SAGE_TEST_TODAY, storedDays, error),
             qPrintable(error.m_cause));

    QCOMPARE(storedDays.size(), 3);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 10, 17));
    QCOMPARE(storedDays.at(2).m_date, QDate(2026, 10, 19));
    QCOMPARE(sales.m_currentBins.size(), 2);
    QCOMPARE(sales.m_currentBins.at(1).m_paidProductAmount, 4827600.0);
}

void SageStoredMallSalesSourceTest::kstTodayIsNotStoredInAnyProcessTimeZone_data()
{
    SageTestTimeZone::addNonKstTimeZoneRows();
}

void SageStoredMallSalesSourceTest::kstTodayIsNotStoredInAnyProcessTimeZone()
{
    QFETCH(QByteArray, timeZone);
    QFETCH(int, januaryOffsetSeconds);
    const SageTestTimeZone::SageTestTimeZoneScope timeZoneScope(timeZone);
    QCOMPARE(SageTestTimeZone::localJanuaryOffsetSeconds(), januaryOffsetSeconds);
    const QDateTime kstRightAfterMidnight(QDate(2026, 10, 19), QTime(15, 0, 3), QTimeZone::UTC);
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository, clockAt(kstRightAfterMidnight));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 10, 19), SAGE_TEST_TODAY)),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 10, 17), SAGE_TEST_TODAY, storedDays, error),
             qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 1);
    QCOMPARE(mallSource.requests().at(0).m_lastDate, SAGE_TEST_TODAY);
    QCOMPARE(mallSource.requests().at(0).m_until, kstRightAfterMidnight.addSecs(-5));
    QCOMPARE(storedDays.size(), 3);
    QCOMPARE(storedDays.at(2).m_date, QDate(2026, 10, 19));
}

void SageStoredMallSalesSourceTest::eachUnstoredGapIsOneRequest()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 9), QDate(2026, 9, 10))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 7), QDate(2026, 9, 12))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 4);
    QCOMPARE(mallSource.requests().at(2).m_firstDate, QDate(2026, 9, 5));
    QCOMPARE(mallSource.requests().at(2).m_lastDate, QDate(2026, 9, 6));
    QCOMPARE(mallSource.requests().at(3).m_firstDate, QDate(2026, 9, 11));
    QCOMPARE(mallSource.requests().at(3).m_lastDate, QDate(2026, 9, 12));
    QCOMPARE(sales.m_currentBins.size(), 6);
    QCOMPARE(sales.m_previousBins.size(), 6);
}

void SageStoredMallSalesSourceTest::failedRunIsDroppedAndFinishedRunsAreStored()
{
    SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));
    mallSource.setFailingRequestNumber(3);

    const bool isFetched =
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 4), QDate(2026, 9, 7))),
                              notCanceled(), sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(error.m_cause, SAGE_TEST_FETCH_ERROR);
    QCOMPARE(mallSource.requests().size(), 3);
    QCOMPARE(mallSource.requests().at(1).m_firstDate, QDate(2026, 8, 31));
    QCOMPARE(mallSource.requests().at(1).m_lastDate, QDate(2026, 8, 31));
    QCOMPARE(mallSource.requests().at(2).m_firstDate, QDate(2026, 9, 5));
    QCOMPARE(mallSource.requests().at(2).m_lastDate, QDate(2026, 9, 7));
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 8, 1), QDate(2026, 9, 30), storedDays, error),
             qPrintable(error.m_cause));
    QCOMPARE(storedDays.size(), 5);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 8, 31));
    QCOMPARE(storedDays.at(4).m_date, QDate(2026, 9, 4));
}

void SageStoredMallSalesSourceTest::canceledRunIsDroppedAndFinishedRunsAreStored()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    const bool isFetched = source.fetchMallSales(
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 4), QDate(2026, 9, 7))),
        [&mallSource]() { return mallSource.requests().size() >= 2; }, sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(error.m_cause, SAGE_TEST_CANCEL_ERROR);
    QCOMPARE(mallSource.requests().size(), 2);
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 8, 1), QDate(2026, 9, 30), storedDays, error),
             qPrintable(error.m_cause));
    QCOMPARE(storedDays.size(), 5);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 8, 31));
    QCOMPARE(storedDays.at(4).m_date, QDate(2026, 9, 4));
}

void SageStoredMallSalesSourceTest::canceledAfterLastRunStoresFetchedDays()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    const bool isFetched = source.fetchMallSales(
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
        [&mallSource]() { return !mallSource.requests().isEmpty(); }, sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(error.m_cause, QStringLiteral("요청이 취소되었습니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Mall=cafe24"));
    QCOMPARE(mallSource.requests().size(), 1);
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 8, 1), QDate(2026, 9, 30), storedDays, error),
             qPrintable(error.m_cause));
    QCOMPARE(storedDays.size(), 4);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 9, 1));
}

void SageStoredMallSalesSourceTest::saveErrorWinsWhenFetchAndSaveBothFail()
{
    SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));
    QVERIFY(QFile::setPermissions(m_config.m_databasePath, SAGE_TEST_READ_ONLY_PERMISSIONS));
    mallSource.setFailingRequestNumber(3);
    mallSource.setFailingErrorKind(SageMallErrorKind::RocketGrowth);

    const bool isFetched =
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 4), QDate(2026, 9, 7))),
                              notCanceled(), sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(error.m_cause, QStringLiteral("SQLite SQL 실행 실패."));
    QCOMPARE(error.m_detail, QStringLiteral("Error=attempt to write a readonly database Unable to fetch row"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QCOMPARE(error.m_kind, SageMallErrorKind::Connection);
    QCOMPARE(mallSource.requests().size(), 3);
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 8, 1), QDate(2026, 9, 30), storedDays, error),
             qPrintable(error.m_cause));
    QCOMPARE(storedDays.size(), 4);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 9, 1));
}

void SageStoredMallSalesSourceTest::failedRunKeepsMallErrorKind()
{
    SageTestHourlySalesSource mallSource;
    mallSource.setFailingRequestNumber(1);
    mallSource.setFailingErrorKind(SageMallErrorKind::RocketGrowth);
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY(
        !source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                               notCanceled(), sales, error));

    QCOMPARE(error.m_cause, SAGE_TEST_FETCH_ERROR);
    QCOMPARE(error.m_kind, SageMallErrorKind::RocketGrowth);
}

void SageStoredMallSalesSourceTest::todayRangeKeepsMallErrorKind()
{
    SageTestHourlySalesSource mallSource;
    mallSource.setFailingRequestNumber(2);
    mallSource.setFailingErrorKind(SageMallErrorKind::RocketGrowth);
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(14, 32), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchMallSales(
        makeRequest(SageSalesPeriodRange::fromToday(SAGE_TEST_TODAY, QTime(0, 0), QTime(14, 32))), notCanceled(), sales,
        error));

    QCOMPARE(error.m_cause, SAGE_TEST_FETCH_ERROR);
    QCOMPARE(error.m_kind, SageMallErrorKind::RocketGrowth);
}

void SageStoredMallSalesSourceTest::failedRunKeepsMallServerResponse()
{
    SageTestHourlySalesSource mallSource;
    mallSource.setFailingRequestNumber(1);
    mallSource.setFailingServerResponse(QStringLiteral("{\"code\": 401, \"message\": \"Unauthorized\"}"));
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY(
        !source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                               notCanceled(), sales, error));

    QCOMPARE(error.m_cause, SAGE_TEST_FETCH_ERROR);
    QCOMPARE(error.m_serverResponse, QStringLiteral("{\"code\": 401, \"message\": \"Unauthorized\"}"));
}

void SageStoredMallSalesSourceTest::refundDeductionFollowsMallSource()
{
    SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });

    QVERIFY(source.canDeductAllRefunds(SageMall::Cafe24));
    mallSource.setCanDeductAllRefunds(false);
    QVERIFY(!source.canDeductAllRefunds(SageMall::Cafe24));
}

void SageStoredMallSalesSourceTest::dayRunFailsWhenMallSourceDoesNotReturnEachRequestedDay_data()
{
    QTest::addColumn<int>("missingLastDayRequestNumber");
    QTest::addColumn<int>("extraDayRequestNumber");
    QTest::addColumn<int>("wrongLastDateRequestNumber");
    QTest::addColumn<int>("shortDayRequestNumber");
    QTest::addColumn<QString>("expectedError");

    QTest::newRow("fewer days") << 3 << 0 << 0 << 0
                                << QStringLiteral("받은 날짜가 요청한 날짜와 다릅니다. Mall=cafe24, "
                                                  "First=2026-09-05, Last=2026-09-07, Days=2");
    QTest::newRow("more days") << 0 << 3 << 0 << 0
                               << QStringLiteral("받은 날짜가 요청한 날짜와 다릅니다. Mall=cafe24, "
                                                 "First=2026-09-05, Last=2026-09-07, Days=4");
    QTest::newRow("different date") << 0 << 0 << 3 << 0
                                    << QStringLiteral("받은 날짜가 요청한 날짜와 다릅니다. Mall=cafe24, "
                                                      "First=2026-09-05, Last=2026-09-07, Days=3");
    QTest::newRow("short hour bins")
        << 0 << 0 << 0 << 3
        << QStringLiteral("받은 날의 시간 칸이 24개가 아닙니다. Mall=cafe24, Date=2026-09-05, Count=23");
}

void SageStoredMallSalesSourceTest::dayRunFailsWhenMallSourceDoesNotReturnEachRequestedDay()
{
    QFETCH(int, missingLastDayRequestNumber);
    QFETCH(int, extraDayRequestNumber);
    QFETCH(int, wrongLastDateRequestNumber);
    QFETCH(int, shortDayRequestNumber);
    QFETCH(QString, expectedError);
    SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));
    mallSource.setMissingLastDayRequestNumber(missingLastDayRequestNumber);
    mallSource.setExtraDayRequestNumber(extraDayRequestNumber);
    mallSource.setWrongLastDateRequestNumber(wrongLastDateRequestNumber);
    mallSource.setShortDayRequestNumber(shortDayRequestNumber);

    const bool isFetched =
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 4), QDate(2026, 9, 7))),
                              notCanceled(), sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(causeThenDetail(error), expectedError);
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QCOMPARE(mallSource.requests().size(), 3);
    QCOMPARE(mallSource.requests().at(2).m_firstDate, QDate(2026, 9, 5));
    QCOMPARE(mallSource.requests().at(2).m_lastDate, QDate(2026, 9, 7));
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 8, 1), QDate(2026, 9, 30), storedDays, error),
             qPrintable(error.m_cause));
    QCOMPARE(storedDays.size(), 5);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 8, 31));
    QCOMPARE(storedDays.at(4).m_date, QDate(2026, 9, 4));
}

void SageStoredMallSalesSourceTest::visitorsNotProvidedIsRestoredFromStoreWhenMallCannotProvideVisitors()
{
    SageTestHourlySalesSource mallSource;
    mallSource.setCanProvideVisitors(false);
    mallSource.setVisitorsProvided(false);
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4)));
    SageMallFetchErrorDto error;

    for (int pass = 0; pass < 2; ++pass) {
        SageMallSalesDto sales;
        QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error.m_cause));

        QCOMPARE(sales.m_isVisitorsProvided, false);
        QCOMPARE(sales.m_currentBins.at(0).m_visitors, 0.0);
        QCOMPARE(sales.m_currentBins.at(0).m_paidProductAmount, 747600.0);
    }
    QCOMPARE(mallSource.requests().size(), 1);
}

void SageStoredMallSalesSourceTest::visitorsMissingStoredDaysAreRequestedAfterDueDaysWhenMallCanProvideVisitors()
{
    SageTestHourlySalesSource mallSource;
    mallSource.setVisitorsProvided(false);
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));
    mallSource.setVisitorsProvided(true);

    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 6))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 4);
    QCOMPARE(mallSource.requests().at(1).m_firstDate, QDate(2026, 8, 30));
    QCOMPARE(mallSource.requests().at(1).m_lastDate, QDate(2026, 8, 31));
    QCOMPARE(mallSource.requests().at(2).m_firstDate, QDate(2026, 9, 5));
    QCOMPARE(mallSource.requests().at(2).m_lastDate, QDate(2026, 9, 6));
    QCOMPARE(mallSource.requests().at(3).m_firstDate, QDate(2026, 9, 1));
    QCOMPARE(mallSource.requests().at(3).m_lastDate, QDate(2026, 9, 4));
    QVERIFY(sales.m_isVisitorsProvided);
    QCOMPARE(sales.m_currentBins.at(0).m_visitors, 1476.0);
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 8, 30), QDate(2026, 9, 6), storedDays, error),
             qPrintable(error.m_cause));
    QCOMPARE(storedDays.size(), 8);
    for (const SageSalesDayDto& day : std::as_const(storedDays)) {
        QVERIFY2(day.m_isVisitorsProvided, qPrintable(day.m_date.toString(Qt::ISODate)));
    }
}

void SageStoredMallSalesSourceTest::visitorsMissingStoredDaysAreRequestedWithoutDueDaysWhenMallCanProvideVisitors()
{
    SageTestHourlySalesSource mallSource;
    mallSource.setVisitorsProvided(false);
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4)));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error.m_cause));
    mallSource.setVisitorsProvided(true);

    QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 2);
    QCOMPARE(mallSource.requests().at(1).m_firstDate, QDate(2026, 9, 1));
    QCOMPARE(mallSource.requests().at(1).m_lastDate, QDate(2026, 9, 4));
    QVERIFY(sales.m_isVisitorsProvided);
    QCOMPARE(sales.m_currentBins.at(0).m_visitors, 1476.0);
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 9, 1), QDate(2026, 9, 4), storedDays, error),
             qPrintable(error.m_cause));
    QCOMPARE(storedDays.size(), 4);
    for (const SageSalesDayDto& day : std::as_const(storedDays)) {
        QVERIFY2(day.m_isVisitorsProvided, qPrintable(day.m_date.toString(Qt::ISODate)));
    }
}

void SageStoredMallSalesSourceTest::visitorsMissingStoredDaysAreRequestedEveryTimeWhileVisitorsAreNotProvided()
{
    SageTestHourlySalesSource mallSource;
    mallSource.setVisitorsProvided(false);
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4)));
    SageMallFetchErrorDto error;

    for (int pass = 0; pass < 3; ++pass) {
        SageMallSalesDto sales;
        QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error.m_cause));

        QCOMPARE(sales.m_isVisitorsProvided, false);
        QCOMPARE(sales.m_currentBins.at(0).m_visitors, 0.0);
        QCOMPARE(sales.m_currentBins.at(0).m_paidProductAmount, 747600.0);
    }
    const QList<SageHourlySalesRequest> mallRequests = mallSource.requests();
    QCOMPARE(mallRequests.size(), 3);
    for (const SageHourlySalesRequest& mallRequest : mallRequests) {
        QCOMPARE(mallRequest.m_firstDate, QDate(2026, 9, 1));
        QCOMPARE(mallRequest.m_lastDate, QDate(2026, 9, 4));
    }
}

void SageStoredMallSalesSourceTest::visitorsMissingStoredDaysAreNotRequestedWhenMallCannotProvideVisitors()
{
    SageTestHourlySalesSource mallSource;
    mallSource.setCanProvideVisitors(false);
    mallSource.setVisitorsProvided(false);
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 6))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 3);
    QCOMPARE(mallSource.requests().at(2).m_firstDate, QDate(2026, 9, 5));
    QCOMPARE(mallSource.requests().at(2).m_lastDate, QDate(2026, 9, 6));
    QVERIFY(!sales.m_isVisitorsProvided);
}

void SageStoredMallSalesSourceTest::visitorsMissingDaysFetchedInThisRunAreNotRequestedAgain()
{
    SageTestHourlySalesSource mallSource;
    mallSource.setVisitorsProvided(false);
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 10, 15), QDate(2026, 10, 16)));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error.m_cause));
    mallSource.setVisitorsProvided(true);

    QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 3);
    QCOMPARE(mallSource.requests().at(0).m_firstDate, QDate(2026, 10, 13));
    QCOMPARE(mallSource.requests().at(0).m_lastDate, QDate(2026, 10, 16));
    QCOMPARE(mallSource.requests().at(1).m_firstDate, QDate(2026, 10, 14));
    QCOMPARE(mallSource.requests().at(1).m_lastDate, QDate(2026, 10, 16));
    QCOMPARE(mallSource.requests().at(2).m_firstDate, QDate(2026, 10, 13));
    QCOMPARE(mallSource.requests().at(2).m_lastDate, QDate(2026, 10, 13));
    QVERIFY(sales.m_isVisitorsProvided);
}

void SageStoredMallSalesSourceTest::dayRangeRequestsUntilFiveSecondsBeforeNow()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           clockAt(QDateTime(SAGE_TEST_TODAY, QTime(14, 32, 10), kstTimeZone())));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchMallSales(
                 makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 10, 19), QDate(2026, 10, 19))),
                 notCanceled(), sales, error),
             qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 1);
    QCOMPARE(mallSource.requests().at(0).m_firstDate, QDate(2026, 10, 18));
    QCOMPARE(mallSource.requests().at(0).m_lastDate, QDate(2026, 10, 19));
    QCOMPARE(mallSource.requests().at(0).m_until, QDateTime(SAGE_TEST_TODAY, QTime(14, 32, 5), kstTimeZone()));
    QCOMPARE(sales.m_currentBins.size(), 1);
    QCOMPARE(sales.m_currentBins.at(0).m_paidProductAmount, 4587600.0);
    QCOMPARE(sales.m_previousBins.size(), 1);
    QCOMPARE(sales.m_previousBins.at(0).m_paidProductAmount, 4347600.0);
}

void SageStoredMallSalesSourceTest::todayRangeRequestsPreviousDayUntilSameTimeOneDayEarlier()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           clockAt(QDateTime(SAGE_TEST_TODAY, QTime(14, 32, 10), kstTimeZone())));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromToday(SAGE_TEST_TODAY, QTime(0, 0), QTime(14, 32))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 2);
    QCOMPARE(mallSource.requests().at(0).m_firstDate, QDate(2026, 10, 19));
    QCOMPARE(mallSource.requests().at(0).m_lastDate, QDate(2026, 10, 19));
    QCOMPARE(mallSource.requests().at(0).m_until, QDateTime(QDate(2026, 10, 19), QTime(14, 32, 5), kstTimeZone()));
    QCOMPARE(mallSource.requests().at(1).m_firstDate, SAGE_TEST_TODAY);
    QCOMPARE(mallSource.requests().at(1).m_lastDate, SAGE_TEST_TODAY);
    QCOMPARE(mallSource.requests().at(1).m_until, QDateTime(SAGE_TEST_TODAY, QTime(14, 32, 5), kstTimeZone()));
    QCOMPARE(sales.m_mall, SageMall::Cafe24);
    QVERIFY(sales.m_isVisitorsProvided);
    QCOMPARE(sales.m_currentBins.at(9).m_paidProductAmount, 200900.0);
    QCOMPARE(sales.m_previousBins.at(14).m_paidProductAmount, 191400.0);
}

void SageStoredMallSalesSourceTest::todayRangeKeepsHoursUpToCurrentHour()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           clockAt(QDateTime(SAGE_TEST_TODAY, QTime(14, 32, 10), kstTimeZone())));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromToday(SAGE_TEST_TODAY, QTime(0, 0), QTime(14, 32))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QCOMPARE(sales.m_currentBins.size(), 15);
    QCOMPARE(sales.m_currentBins.first().m_paidProductAmount, 200000.0);
    QCOMPARE(sales.m_currentBins.last().m_paidProductAmount, 201400.0);
    QCOMPARE(sales.m_previousBins.size(), 15);
    QCOMPARE(sales.m_previousBins.first().m_paidProductAmount, 190000.0);
    QCOMPARE(sales.m_previousBins.last().m_paidProductAmount, 191400.0);
}

void SageStoredMallSalesSourceTest::todayHoursRangeKeepsWholeHoursBeforeEndHour()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           clockAt(QDateTime(SAGE_TEST_TODAY, QTime(14, 32, 10), kstTimeZone())));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchMallSales(
                 makeRequest(SageSalesPeriodRange::fromTodayHours(SAGE_TEST_TODAY, QTime(9, 0), QTime(13, 0))),
                 notCanceled(), sales, error),
             qPrintable(error.m_cause));

    QCOMPARE(sales.m_currentBins.size(), 4);
    QCOMPARE(sales.m_currentBins.first().m_paidProductAmount, 200900.0);
    QCOMPARE(sales.m_currentBins.last().m_paidProductAmount, 201200.0);
    QCOMPARE(sales.m_previousBins.size(), 4);
}

void SageStoredMallSalesSourceTest::todayHoursRangeRequestsPreviousDayWithSameUntil()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           clockAt(QDateTime(SAGE_TEST_TODAY, QTime(14, 32, 10), kstTimeZone())));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchMallSales(
                 makeRequest(SageSalesPeriodRange::fromTodayHours(SAGE_TEST_TODAY, QTime(9, 0), QTime(13, 0))),
                 notCanceled(), sales, error),
             qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 2);
    QCOMPARE(mallSource.requests().at(0).m_firstDate, QDate(2026, 10, 19));
    QCOMPARE(mallSource.requests().at(0).m_until, QDateTime(SAGE_TEST_TODAY, QTime(14, 32, 5), kstTimeZone()));
    QCOMPARE(mallSource.requests().at(1).m_firstDate, SAGE_TEST_TODAY);
    QCOMPARE(mallSource.requests().at(1).m_until, QDateTime(SAGE_TEST_TODAY, QTime(14, 32, 5), kstTimeZone()));
}

void SageStoredMallSalesSourceTest::todayRangeRightAfterMidnightRequestsUntilBeforeToday()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           clockAt(QDateTime(SAGE_TEST_TODAY, QTime(0, 0, 3), kstTimeZone())));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromToday(SAGE_TEST_TODAY, QTime(0, 0), QTime(0, 0))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 2);
    QCOMPARE(mallSource.requests().at(0).m_firstDate, QDate(2026, 10, 19));
    QCOMPARE(mallSource.requests().at(0).m_until, QDateTime(QDate(2026, 10, 18), QTime(23, 59, 58), kstTimeZone()));
    QCOMPARE(mallSource.requests().at(1).m_firstDate, SAGE_TEST_TODAY);
    QCOMPARE(mallSource.requests().at(1).m_until, QDateTime(QDate(2026, 10, 19), QTime(23, 59, 58), kstTimeZone()));
    QCOMPARE(sales.m_currentBins.size(), 1);
    QCOMPARE(sales.m_previousBins.size(), 1);
}

void SageStoredMallSalesSourceTest::todayRangeIsNotStored()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0), kstTimeZone()); });
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromToday(SAGE_TEST_TODAY, QTime(0, 0), QTime(12, 0))),
                              notCanceled(), sales, error),
        qPrintable(error.m_cause));

    QCOMPARE(mallSource.requests().size(), 2);
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 10, 19), SAGE_TEST_TODAY, storedDays, error),
             qPrintable(error.m_cause));
    QVERIFY(storedDays.isEmpty());
}

void SageStoredMallSalesSourceTest::todayRangeFailsWhenMallSourceDoesNotReturnOneFullDay_data()
{
    QTest::addColumn<int>("shortDayRequestNumber");
    QTest::addColumn<int>("emptyDaysRequestNumber");
    QTest::addColumn<int>("extraDayRequestNumber");
    QTest::addColumn<int>("expectedRequestCount");
    QTest::addColumn<QString>("expectedError");

    QTest::newRow("short hour bins")
        << 2 << 0 << 0 << 2
        << QStringLiteral("받은 날의 시간 칸이 24개가 아닙니다. Mall=cafe24, Date=2026-10-20, Count=23");
    QTest::newRow("no day") << 0 << 2 << 0 << 2
                            << QStringLiteral("받은 날짜가 요청한 날짜와 다릅니다. Mall=cafe24, "
                                              "First=2026-10-20, Last=2026-10-20, Days=0");
    QTest::newRow("two days") << 0 << 0 << 1 << 1
                              << QStringLiteral("받은 날짜가 요청한 날짜와 다릅니다. Mall=cafe24, "
                                                "First=2026-10-19, Last=2026-10-19, Days=2");
}

void SageStoredMallSalesSourceTest::todayRangeFailsWhenMallSourceDoesNotReturnOneFullDay()
{
    QFETCH(int, shortDayRequestNumber);
    QFETCH(int, emptyDaysRequestNumber);
    QFETCH(int, extraDayRequestNumber);
    QFETCH(int, expectedRequestCount);
    QFETCH(QString, expectedError);
    SageTestHourlySalesSource mallSource;
    mallSource.setShortDayRequestNumber(shortDayRequestNumber);
    mallSource.setEmptyDaysRequestNumber(emptyDaysRequestNumber);
    mallSource.setExtraDayRequestNumber(extraDayRequestNumber);
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           clockAt(QDateTime(SAGE_TEST_TODAY, QTime(14, 32, 10), kstTimeZone())));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    const bool isFetched =
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromToday(SAGE_TEST_TODAY, QTime(0, 0), QTime(14, 32))),
                              notCanceled(), sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(causeThenDetail(error), expectedError);
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QCOMPARE(mallSource.requests().size(), expectedRequestCount);
}

QTEST_GUILESS_MAIN(SageStoredMallSalesSourceTest)

#include "SageStoredMallSalesSourceTest.moc"
