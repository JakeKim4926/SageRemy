#include "infra/mall/SageStoredMallSalesSource.h"

#include "core/dashboard/SageDashboardDefine.h"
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

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>

#include <functional>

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
    bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, QString& outError) const override
    {
        Q_UNUSED(isCanceled)
        Q_UNUSED(outError)
        ++m_passThroughCount;
        outSales = SageMallSalesDto();
        outSales.m_mall = request.m_mall;
        return true;
    }

    bool fetchHourlySales(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                          QList<SageSalesDayDto>& outDays, QString& outError) const override
    {
        if (isCanceled()) {
            outError = SAGE_TEST_CANCEL_ERROR;
            return false;
        }
        m_requests.append(request);
        if (m_requests.size() == m_failingRequestNumber) {
            outError = SAGE_TEST_FETCH_ERROR;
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
        return true;
    }

    QList<SageHourlySalesRequest> requests() const
    {
        return m_requests;
    }

    int passThroughCount() const
    {
        return m_passThroughCount;
    }

    void setFailingRequestNumber(int requestNumber)
    {
        m_failingRequestNumber = requestNumber;
    }

    void setShortDayRequestNumber(int requestNumber)
    {
        m_shortDayRequestNumber = requestNumber;
    }

    void setVisitorsProvided(bool isVisitorsProvided)
    {
        m_isVisitorsProvided = isVisitorsProvided;
    }

private:
    mutable QList<SageHourlySalesRequest> m_requests{};
    mutable int m_passThroughCount = 0;
    int m_failingRequestNumber = 0;
    int m_shortDayRequestNumber = 0;
    bool m_isVisitorsProvided = true;
};

SageSalesRequest makeRequest(const SageSalesPeriodRange& range)
{
    SageSalesRequest request;
    request.m_mall = SageMall::Cafe24;
    request.m_range = range;
    return request;
}

std::function<bool()> notCanceled()
{
    return []() { return false; };
}

}

class SageStoredMallSalesSourceTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void storedRangeIsDrawnWithoutMallRequests();
    void dayBinsAreSumsOfHourBins();
    void recentSevenDaysAndTodayAreRequestedAgain();
    void todayIsNotStored();
    void eachUnstoredGapIsOneRequest();
    void failedRunIsDroppedAndFinishedRunsAreStored();
    void canceledRunIsDroppedAndFinishedRunsAreStored();
    void canceledAfterLastRunStoresFetchedDays();
    void saveErrorWinsWhenFetchAndSaveBothFail();
    void visitorsNotProvidedIsRestoredFromStore();
    void todayRangeGoesToMallSourceWithoutStore();

private:
    QTemporaryDir m_temporaryDirectory{};
    SageDbConfig m_config{};
};

void SageStoredMallSalesSourceTest::init()
{
    QVERIFY(m_temporaryDirectory.isValid());
    m_config.m_databasePath =
        m_temporaryDirectory.filePath(QStringLiteral("%1.db").arg(QString::fromLatin1(QTest::currentTestFunction())));
    QString error;
    QVERIFY2(SageSchemaInitializer(m_config).prepare(error), qPrintable(error));
}

void SageStoredMallSalesSourceTest::storedRangeIsDrawnWithoutMallRequests()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4)));
    SageMallSalesDto firstSales;
    SageMallSalesDto secondSales;
    QString error;

    QVERIFY2(source.fetchMallSales(request, notCanceled(), firstSales, error), qPrintable(error));
    QCOMPARE(mallSource.requests().size(), 1);
    QCOMPARE(mallSource.requests().at(0).m_firstDate, QDate(2026, 9, 1));
    QCOMPARE(mallSource.requests().at(0).m_lastDate, QDate(2026, 9, 4));

    QVERIFY2(source.fetchMallSales(request, notCanceled(), secondSales, error), qPrintable(error));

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
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4)));
    QString error;

    for (int pass = 0; pass < 2; ++pass) {
        SageMallSalesDto sales;
        QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error));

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
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 10, 10), SAGE_TEST_TODAY));
    SageMallSalesDto sales;
    QString error;

    QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error));
    QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error));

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
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    SageMallSalesDto sales;
    QString error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 10, 19), SAGE_TEST_TODAY)),
                              notCanceled(), sales, error),
        qPrintable(error));

    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 10, 17), SAGE_TEST_TODAY, storedDays, error),
             qPrintable(error));

    QCOMPARE(storedDays.size(), 3);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 10, 17));
    QCOMPARE(storedDays.at(2).m_date, QDate(2026, 10, 19));
    QCOMPARE(sales.m_currentBins.size(), 2);
    QCOMPARE(sales.m_currentBins.at(1).m_paidProductAmount, 4827600.0);
}

void SageStoredMallSalesSourceTest::eachUnstoredGapIsOneRequest()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    SageMallSalesDto sales;
    QString error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error));
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 9), QDate(2026, 9, 10))),
                              notCanceled(), sales, error),
        qPrintable(error));

    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 7), QDate(2026, 9, 12))),
                              notCanceled(), sales, error),
        qPrintable(error));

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
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    SageMallSalesDto sales;
    QString error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error));
    mallSource.setFailingRequestNumber(3);

    const bool isFetched =
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 4), QDate(2026, 9, 7))),
                              notCanceled(), sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(error, SAGE_TEST_FETCH_ERROR);
    QCOMPARE(mallSource.requests().size(), 3);
    QCOMPARE(mallSource.requests().at(1).m_firstDate, QDate(2026, 8, 31));
    QCOMPARE(mallSource.requests().at(1).m_lastDate, QDate(2026, 8, 31));
    QCOMPARE(mallSource.requests().at(2).m_firstDate, QDate(2026, 9, 5));
    QCOMPARE(mallSource.requests().at(2).m_lastDate, QDate(2026, 9, 7));
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 8, 1), QDate(2026, 9, 30), storedDays, error),
             qPrintable(error));
    QCOMPARE(storedDays.size(), 5);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 8, 31));
    QCOMPARE(storedDays.at(4).m_date, QDate(2026, 9, 4));
}

void SageStoredMallSalesSourceTest::canceledRunIsDroppedAndFinishedRunsAreStored()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    SageMallSalesDto sales;
    QString error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error));

    const bool isFetched = source.fetchMallSales(
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 4), QDate(2026, 9, 7))),
        [&mallSource]() { return mallSource.requests().size() >= 2; }, sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(error, SAGE_TEST_CANCEL_ERROR);
    QCOMPARE(mallSource.requests().size(), 2);
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 8, 1), QDate(2026, 9, 30), storedDays, error),
             qPrintable(error));
    QCOMPARE(storedDays.size(), 5);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 8, 31));
    QCOMPARE(storedDays.at(4).m_date, QDate(2026, 9, 4));
}

void SageStoredMallSalesSourceTest::canceledAfterLastRunStoresFetchedDays()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    SageMallSalesDto sales;
    QString error;

    const bool isFetched = source.fetchMallSales(
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
        [&mallSource]() { return !mallSource.requests().isEmpty(); }, sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=cafe24"));
    QCOMPARE(mallSource.requests().size(), 1);
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 8, 1), QDate(2026, 9, 30), storedDays, error),
             qPrintable(error));
    QCOMPARE(storedDays.size(), 4);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 9, 1));
}

void SageStoredMallSalesSourceTest::saveErrorWinsWhenFetchAndSaveBothFail()
{
    SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    SageMallSalesDto sales;
    QString error;
    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4))),
                              notCanceled(), sales, error),
        qPrintable(error));
    mallSource.setShortDayRequestNumber(2);
    mallSource.setFailingRequestNumber(3);

    const bool isFetched =
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 4), QDate(2026, 9, 7))),
                              notCanceled(), sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(error, QStringLiteral("시간 칸이 24개가 아닙니다. Date=2026-08-31, Count=23"));
    QCOMPARE(mallSource.requests().size(), 3);
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 8, 1), QDate(2026, 9, 30), storedDays, error),
             qPrintable(error));
    QCOMPARE(storedDays.size(), 4);
    QCOMPARE(storedDays.at(0).m_date, QDate(2026, 9, 1));
}

void SageStoredMallSalesSourceTest::visitorsNotProvidedIsRestoredFromStore()
{
    SageTestHourlySalesSource mallSource;
    mallSource.setVisitorsProvided(false);
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    const SageSalesRequest request =
        makeRequest(SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4)));
    QString error;

    for (int pass = 0; pass < 2; ++pass) {
        SageMallSalesDto sales;
        QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error));

        QCOMPARE(sales.m_isVisitorsProvided, false);
        QCOMPARE(sales.m_currentBins.at(0).m_visitors, 0.0);
        QCOMPARE(sales.m_currentBins.at(0).m_paidProductAmount, 747600.0);
    }
    QCOMPARE(mallSource.requests().size(), 1);
}

void SageStoredMallSalesSourceTest::todayRangeGoesToMallSourceWithoutStore()
{
    const SageTestHourlySalesSource mallSource;
    const SageMallSalesRepository repository(m_config);
    const SageStoredMallSalesSource source(mallSource, repository,
                                           []() { return QDateTime(SAGE_TEST_TODAY, QTime(12, 0)); });
    SageMallSalesDto sales;
    QString error;

    QVERIFY2(
        source.fetchMallSales(makeRequest(SageSalesPeriodRange::fromToday(SAGE_TEST_TODAY, QTime(0, 0), QTime(12, 0))),
                              notCanceled(), sales, error),
        qPrintable(error));

    QCOMPARE(mallSource.passThroughCount(), 1);
    QVERIFY(mallSource.requests().isEmpty());
    QList<SageSalesDayDto> storedDays;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 10, 19), SAGE_TEST_TODAY, storedDays, error),
             qPrintable(error));
    QVERIFY(storedDays.isEmpty());
}

QTEST_GUILESS_MAIN(SageStoredMallSalesSourceTest)

#include "SageStoredMallSalesSourceTest.moc"
