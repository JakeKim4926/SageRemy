#include "infra/db/SageMallSalesRepository.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/db/SageDbConfig.h"
#include "infra/db/SageDbConnection.h"
#include "infra/db/SageSchemaInitializer.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QDate>
#include <QFuture>
#include <QList>
#include <QObject>
#include <QSemaphore>
#include <QSqlQuery>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QThreadPool>
#include <QtConcurrentRun>

#include <utility>

namespace {

const int SAGE_TEST_CONCURRENT_DAY_COUNT = 31;

struct SageTestSaveResult
{
    bool m_isSaved = false;
    SageMallFetchErrorDto m_error{};
};

SageSalesDayDto makeDay(const QDate& date, double base, bool isVisitorsProvided)
{
    SageSalesDayDto day;
    day.m_date = date;
    day.m_isVisitorsProvided = isVisitorsProvided;
    for (int hour = 0; hour < 24; ++hour) {
        SageSalesBinDto bin;
        bin.m_paidProductAmount = base + hour * 1000.0;
        bin.m_refundedProductAmount = base + hour * 100.0;
        bin.m_shippingFee = base + hour * 10.0;
        bin.m_productOrders = hour + 1.0;
        bin.m_refundedProductOrders = hour + 0.5;
        bin.m_visitors = isVisitorsProvided ? hour + 20.0 : 0.0;
        day.m_hourBins.append(bin);
    }
    return day;
}

void compareBins(const SageSalesBinDto& actual, const SageSalesBinDto& expected)
{
    QCOMPARE(actual.m_paidProductAmount, expected.m_paidProductAmount);
    QCOMPARE(actual.m_refundedProductAmount, expected.m_refundedProductAmount);
    QCOMPARE(actual.m_shippingFee, expected.m_shippingFee);
    QCOMPARE(actual.m_productOrders, expected.m_productOrders);
    QCOMPARE(actual.m_refundedProductOrders, expected.m_refundedProductOrders);
    QCOMPARE(actual.m_visitors, expected.m_visitors);
}

void compareDays(const SageSalesDayDto& actual, const SageSalesDayDto& expected)
{
    QCOMPARE(actual.m_date, expected.m_date);
    QCOMPARE(actual.m_isVisitorsProvided, expected.m_isVisitorsProvided);
    QCOMPARE(actual.m_hourBins.size(), expected.m_hourBins.size());
    for (int hour = 0; hour < expected.m_hourBins.size(); ++hour) {
        compareBins(actual.m_hourBins.at(hour), expected.m_hourBins.at(hour));
    }
}

QList<SageSalesDayDto> makeMallDays(int mallIndex, int dayCount)
{
    QList<SageSalesDayDto> days;
    for (int dayIndex = 0; dayIndex < dayCount; ++dayIndex) {
        days.append(makeDay(QDate(2026, 8, 1).addDays(dayIndex), (mallIndex + 1) * 100000.0 + dayIndex * 1000.0, true));
    }
    return days;
}

}

class SageMallSalesRepositoryTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void selectDaysReturnsSavedHourValues();
    void selectDaysReturnsNothingWhenNotSaved();
    void selectDaysKeepsMallsAndDateRangeApart();
    void saveDaysReplacesSavedDay();
    void visitorsNotProvidedIsSavedAsNullAndRestored();
    void saveDaysFailsWithoutSchema();
    void saveDaysRejectsDayWithoutTwentyFourHourBins();
    void saveDaysRollsBackWhenLaterDayFails();
    void saveDaysFromFourMallsAtOnceSavesEveryDay();
    void deleteStoredSalesDeletesOnlyThatMall();
    void deleteStoredSalesFailsWithoutSchema();

private:
    QTemporaryDir m_temporaryDirectory{};
    SageDbConfig m_config{};
};

void SageMallSalesRepositoryTest::init()
{
    QVERIFY(m_temporaryDirectory.isValid());
    m_config.m_databasePath =
        m_temporaryDirectory.filePath(QStringLiteral("%1.db").arg(QString::fromLatin1(QTest::currentTestFunction())));
    QString error;
    QVERIFY2(SageSchemaInitializer(m_config).prepare(error), qPrintable(error));
}

void SageMallSalesRepositoryTest::selectDaysReturnsSavedHourValues()
{
    const SageMallSalesRepository repository(m_config);
    const QList<SageSalesDayDto> days = {makeDay(QDate(2026, 9, 1), 5000.0, true),
                                         makeDay(QDate(2026, 9, 2), 7000.0, true)};
    SageMallFetchErrorDto error;

    QVERIFY2(repository.saveDays(SageMall::Cafe24, days, error), qPrintable(error.m_cause));
    QList<SageSalesDayDto> selected;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2026, 9, 1), QDate(2026, 9, 2), selected, error),
             qPrintable(error.m_cause));

    QCOMPARE(selected.size(), 2);
    compareDays(selected.at(0), days.at(0));
    compareDays(selected.at(1), days.at(1));
}

void SageMallSalesRepositoryTest::selectDaysReturnsNothingWhenNotSaved()
{
    const SageMallSalesRepository repository(m_config);
    QList<SageSalesDayDto> selected = {makeDay(QDate(2026, 9, 1), 1.0, true)};
    SageMallFetchErrorDto error;

    QVERIFY2(repository.selectDays(SageMall::Naver, QDate(2026, 9, 1), QDate(2026, 9, 30), selected, error),
             qPrintable(error.m_cause));

    QVERIFY(selected.isEmpty());
}

void SageMallSalesRepositoryTest::selectDaysKeepsMallsAndDateRangeApart()
{
    const SageMallSalesRepository repository(m_config);
    SageMallFetchErrorDto error;
    QVERIFY2(repository.saveDays(SageMall::Naver,
                                 {makeDay(QDate(2026, 8, 31), 1000.0, false), makeDay(QDate(2026, 9, 1), 2000.0, false),
                                  makeDay(QDate(2026, 9, 3), 3000.0, false)},
                                 error),
             qPrintable(error.m_cause));
    QVERIFY2(repository.saveDays(SageMall::Coupang, {makeDay(QDate(2026, 9, 2), 9000.0, false)}, error),
             qPrintable(error.m_cause));

    QList<SageSalesDayDto> selected;
    QVERIFY2(repository.selectDays(SageMall::Naver, QDate(2026, 9, 1), QDate(2026, 9, 2), selected, error),
             qPrintable(error.m_cause));

    QCOMPARE(selected.size(), 1);
    compareDays(selected.at(0), makeDay(QDate(2026, 9, 1), 2000.0, false));
}

void SageMallSalesRepositoryTest::saveDaysReplacesSavedDay()
{
    const SageMallSalesRepository repository(m_config);
    SageMallFetchErrorDto error;
    QVERIFY2(repository.saveDays(SageMall::Coupang, {makeDay(QDate(2026, 9, 1), 1000.0, true)}, error),
             qPrintable(error.m_cause));

    const SageSalesDayDto replacement = makeDay(QDate(2026, 9, 1), 4000.0, true);
    QVERIFY2(repository.saveDays(SageMall::Coupang, {replacement}, error), qPrintable(error.m_cause));
    QList<SageSalesDayDto> selected;
    QVERIFY2(repository.selectDays(SageMall::Coupang, QDate(2026, 9, 1), QDate(2026, 9, 1), selected, error),
             qPrintable(error.m_cause));

    QCOMPARE(selected.size(), 1);
    compareDays(selected.at(0), replacement);
}

void SageMallSalesRepositoryTest::visitorsNotProvidedIsSavedAsNullAndRestored()
{
    const SageMallSalesRepository repository(m_config);
    SageMallFetchErrorDto error;
    QVERIFY2(repository.saveDays(SageMall::Naver, {makeDay(QDate(2026, 9, 1), 1000.0, false)}, error),
             qPrintable(error.m_cause));

    {
        SageDbConnection connection(m_config);
        QString connectionError;
        QVERIFY2(connection.open(connectionError), qPrintable(connectionError));
        QSqlQuery query(connection.database());
        QVERIFY(query.exec(QStringLiteral("SELECT COUNT(*), COUNT(visitors) FROM SageMallSalesHour "
                                          "WHERE mall = 'naver' AND sales_date = '2026-09-01';")));
        QVERIFY(query.next());
        QCOMPARE(query.value(0).toInt(), 24);
        QCOMPARE(query.value(1).toInt(), 0);
    }

    QList<SageSalesDayDto> selected;
    QVERIFY2(repository.selectDays(SageMall::Naver, QDate(2026, 9, 1), QDate(2026, 9, 1), selected, error),
             qPrintable(error.m_cause));
    QCOMPARE(selected.size(), 1);
    QCOMPARE(selected.at(0).m_isVisitorsProvided, false);
    QCOMPARE(selected.at(0).m_hourBins.at(12).m_visitors, 0.0);
}

void SageMallSalesRepositoryTest::deleteStoredSalesDeletesOnlyThatMall()
{
    const SageMallSalesRepository repository(m_config);
    const QList<SageSalesDayDto> cafe24Days = {makeDay(QDate(2025, 1, 1), 3000.0, true),
                                               makeDay(QDate(2026, 9, 1), 5000.0, false)};
    const QList<SageSalesDayDto> naverDays = {makeDay(QDate(2026, 9, 1), 9000.0, false)};
    SageMallFetchErrorDto error;
    QVERIFY2(repository.saveDays(SageMall::Cafe24, cafe24Days, error), qPrintable(error.m_cause));
    QVERIFY2(repository.saveDays(SageMall::Naver, naverDays, error), qPrintable(error.m_cause));

    QVERIFY2(repository.deleteStoredSales(SageMall::Cafe24, error), qPrintable(error.m_cause));

    QList<SageSalesDayDto> selected;
    QVERIFY2(repository.selectDays(SageMall::Cafe24, QDate(2000, 1, 1), QDate(2099, 12, 31), selected, error),
             qPrintable(error.m_cause));
    QVERIFY(selected.isEmpty());
    QVERIFY2(repository.selectDays(SageMall::Naver, QDate(2000, 1, 1), QDate(2099, 12, 31), selected, error),
             qPrintable(error.m_cause));
    QCOMPARE(selected.size(), 1);
    compareDays(selected.at(0), naverDays.at(0));
    QVERIFY2(repository.deleteStoredSales(SageMall::Cafe24, error), qPrintable(error.m_cause));
}

void SageMallSalesRepositoryTest::deleteStoredSalesFailsWithoutSchema()
{
    SageDbConfig config;
    config.m_databasePath = m_temporaryDirectory.filePath(QStringLiteral("empty-delete.db"));
    const SageMallSalesRepository repository(config);
    SageMallFetchErrorDto error;

    QVERIFY(!repository.deleteStoredSales(SageMall::Cafe24, error));

    QCOMPARE(error.m_cause, QStringLiteral("SQLite SQL 실행 실패."));
    QVERIFY(error.m_detail.startsWith(QStringLiteral("Error=")));
}

void SageMallSalesRepositoryTest::saveDaysFailsWithoutSchema()
{
    SageDbConfig config;
    config.m_databasePath = m_temporaryDirectory.filePath(QStringLiteral("empty.db"));
    const SageMallSalesRepository repository(config);
    SageMallFetchErrorDto error;

    QCOMPARE(repository.saveDays(SageMall::Naver, {makeDay(QDate(2026, 9, 1), 1000.0, true)}, error), false);

    QCOMPARE(error.m_cause, QStringLiteral("SQLite SQL 실행 실패."));
    QVERIFY(error.m_detail.startsWith(QStringLiteral("Error=")));
}

void SageMallSalesRepositoryTest::saveDaysRejectsDayWithoutTwentyFourHourBins()
{
    const SageMallSalesRepository repository(m_config);
    SageSalesDayDto shortDay = makeDay(QDate(2026, 9, 2), 2000.0, true);
    shortDay.m_hourBins.removeLast();
    SageMallFetchErrorDto error;

    QCOMPARE(repository.saveDays(SageMall::Naver, {makeDay(QDate(2026, 9, 1), 1000.0, true), shortDay}, error), false);

    QCOMPARE(error.m_cause, QStringLiteral("시간 칸이 24개가 아닙니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Date=2026-09-02, Count=23"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QList<SageSalesDayDto> selected;
    QVERIFY2(repository.selectDays(SageMall::Naver, QDate(2026, 9, 1), QDate(2026, 9, 2), selected, error),
             qPrintable(error.m_cause));
    QVERIFY(selected.isEmpty());
}

void SageMallSalesRepositoryTest::saveDaysRollsBackWhenLaterDayFails()
{
    const SageMallSalesRepository repository(m_config);
    const SageSalesDayDto storedDay = makeDay(QDate(2026, 9, 1), 1000.0, true);
    SageMallFetchErrorDto error;
    QVERIFY2(repository.saveDays(SageMall::Naver, {storedDay}, error), qPrintable(error.m_cause));
    {
        SageDbConnection connection(m_config);
        QString connectionError;
        QVERIFY2(connection.open(connectionError), qPrintable(connectionError));
        QSqlQuery query(connection.database());
        QVERIFY(query.exec(QStringLiteral("CREATE TRIGGER block_second_day BEFORE INSERT ON SageMallSalesHour "
                                          "WHEN NEW.sales_date = '2026-09-02' "
                                          "BEGIN SELECT RAISE(ABORT, 'blocked'); END;")));
    }

    QCOMPARE(repository.saveDays(SageMall::Naver,
                                 {makeDay(QDate(2026, 9, 1), 4000.0, true), makeDay(QDate(2026, 9, 2), 5000.0, true)},
                                 error),
             false);

    QCOMPARE(error.m_cause, QStringLiteral("SQLite SQL 실행 실패."));
    QVERIFY(error.m_detail.contains(QStringLiteral("blocked")));
    QList<SageSalesDayDto> selected;
    QVERIFY2(repository.selectDays(SageMall::Naver, QDate(2026, 9, 1), QDate(2026, 9, 2), selected, error),
             qPrintable(error.m_cause));
    QCOMPARE(selected.size(), 1);
    compareDays(selected.at(0), storedDay);
}

void SageMallSalesRepositoryTest::saveDaysFromFourMallsAtOnceSavesEveryDay()
{
    const SageMallSalesRepository repository(m_config);
    const QList<SageMall> malls = {SageMall::Naver, SageMall::Coupang, SageMall::Cafe24, SageMall::Kurly};
    const int mallCount = static_cast<int>(malls.size());
    QSemaphore readyMalls;
    QSemaphore startSaving;
    QThreadPool savePool;
    savePool.setMaxThreadCount(mallCount);

    QList<QFuture<SageTestSaveResult>> saves;
    for (int mallIndex = 0; mallIndex < mallCount; ++mallIndex) {
        const SageMall mall = malls.at(mallIndex);
        saves.append(QtConcurrent::run(&savePool, [&repository, &readyMalls, &startSaving, mall, mallIndex]() {
            const QList<SageSalesDayDto> days = makeMallDays(mallIndex, SAGE_TEST_CONCURRENT_DAY_COUNT);
            readyMalls.release();
            startSaving.acquire();
            SageTestSaveResult result;
            result.m_isSaved = repository.saveDays(mall, days, result.m_error);
            return result;
        }));
    }
    readyMalls.acquire(mallCount);
    startSaving.release(mallCount);

    for (const QFuture<SageTestSaveResult>& save : std::as_const(saves)) {
        const SageTestSaveResult result = save.result();
        QVERIFY2(result.m_isSaved, qPrintable(result.m_error.m_cause));
    }
    for (int mallIndex = 0; mallIndex < mallCount; ++mallIndex) {
        const QList<SageSalesDayDto> expectedDays = makeMallDays(mallIndex, SAGE_TEST_CONCURRENT_DAY_COUNT);
        QList<SageSalesDayDto> selected;
        SageMallFetchErrorDto error;
        QVERIFY2(repository.selectDays(malls.at(mallIndex), expectedDays.first().m_date, expectedDays.last().m_date,
                                       selected, error),
                 qPrintable(error.m_cause));
        QCOMPARE(selected.size(), SAGE_TEST_CONCURRENT_DAY_COUNT);
        for (int dayIndex = 0; dayIndex < SAGE_TEST_CONCURRENT_DAY_COUNT; ++dayIndex) {
            compareDays(selected.at(dayIndex), expectedDays.at(dayIndex));
        }
    }
}

QTEST_GUILESS_MAIN(SageMallSalesRepositoryTest)

#include "SageMallSalesRepositoryTest.moc"
