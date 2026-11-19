#include "infra/mall/SageDemoMallSalesSource.h"

#include "SageTestMallFile.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesRequest.h"
#include "core/dashboard/SageSalesSummary.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QList>
#include <QObject>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>

using SageTestMallFile::writeIni;

namespace {

const QDate SAGE_TEST_DESIGN_REFERENCE_DATE(2026, 10, 7);

QDateTime designNow()
{
    return QDateTime(SAGE_TEST_DESIGN_REFERENCE_DATE, QTime(14, 32), kstTimeZone());
}

SageSalesPeriodRange designRange(SageSalesPeriod period)
{
    if (period == SageSalesPeriod::Today) {
        return SageSalesPeriodRange::fromToday(SAGE_TEST_DESIGN_REFERENCE_DATE, QTime(0, 0), QTime(14, 32));
    }
    if (period == SageSalesPeriod::RecentWeek) {
        return SageSalesPeriodRange::fromRecentDays(7, SAGE_TEST_DESIGN_REFERENCE_DATE);
    }
    if (period == SageSalesPeriod::RecentMonth) {
        return SageSalesPeriodRange::fromRecentDays(30, SAGE_TEST_DESIGN_REFERENCE_DATE);
    }
    return SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 23), QDate(2026, 10, 6));
}

SageSalesRequest makeRequest(SageMall mall, const SageSalesPeriodRange& range)
{
    SageSalesRequest request;
    request.m_mall = mall;
    request.m_range = range;
    return request;
}

QList<SageMallSalesDto> designSales(const SageDemoMallSalesSource& source, SageSalesPeriod period)
{
    QList<SageMallSalesDto> salesList;
    for (const SageMall mall : SAGE_MALLS) {
        salesList.append(source.demoSales(makeRequest(mall, designRange(period))));
    }
    return salesList;
}

const QByteArray SAGE_TEST_ALL_NORMAL_INI = "[naver]\ndemo_state=normal\n\n[coupang]\ndemo_state=normal\n\n"
                                            "[cafe24]\ndemo_state=normal\n\n[kurly]\ndemo_state=normal\n";

}

class SageDemoMallSalesSourceTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void designTotalsMatch_data();
    void designTotalsMatch();
    void designMallValuesMatch_data();
    void designMallValuesMatch();
    void firstDesignDayMatchesRandomSequence();
    void kurlyDoesNotProvideVisitors();
    void todayHasOneBinPerHourUntilNow();
    void todayOnTheHourKeepsCurrentHourLikeDesign();
    void todaySelectedHoursMatchDesign();
    void todayEndOnTheHourDiffersFromCurrentTime();
    void historyDaysDoNotChangeRecentDays();
    void historyDaysStayPositiveForTwoYears();
    void demoValuesDoNotDependOnBasis();
    void responseDelaySkipsUnlinkedMalls();
    void responseDelaySkipsMallsLinkedOnlyByCredentials();
    void normalStateRespondsAfterDelay();
    void errorStateFailsWithCause();
    void loadingStateWaitsUntilCanceled();
    void unlinkedStateFailsWithoutWaiting();
    void cancelStopsWaiting();
    void fetchUsesDateAtRequestTime();
    void everyMallDeductsAllRefunds();

private:
    QString iniPath() const;

private:
    QTemporaryDir m_tempDir{};
};

void SageDemoMallSalesSourceTest::init()
{
    QVERIFY(m_tempDir.isValid());
    QFile::remove(iniPath());
}

void SageDemoMallSalesSourceTest::designTotalsMatch_data()
{
    QTest::addColumn<int>("period");
    QTest::addColumn<int>("metric");
    QTest::addColumn<QString>("expectedTotal");
    QTest::addColumn<QString>("expectedPreviousTotal");
    QTest::addColumn<QString>("expectedDelta");

    QTest::newRow("month-revenue") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                   << static_cast<int>(SageSalesMetric::Revenue) << QStringLiteral("1,151,745,578")
                                   << QStringLiteral("1,069,831,487") << QStringLiteral("▲ 7.7%");
    QTest::newRow("month-visitors") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                    << static_cast<int>(SageSalesMetric::Visitors) << QStringLiteral("853,510")
                                    << QStringLiteral("792,950") << QStringLiteral("▲ 7.6%");
    QTest::newRow("month-aov") << static_cast<int>(SageSalesPeriod::RecentMonth)
                               << static_cast<int>(SageSalesMetric::AverageOrderValue) << QStringLiteral("39,515")
                               << QStringLiteral("39,807") << QStringLiteral("▼ 0.7%");
    QTest::newRow("month-conversion") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                      << static_cast<int>(SageSalesMetric::ConversionRate) << QStringLiteral("3.18%")
                                      << QStringLiteral("3.17%") << QStringLiteral("▲ 0.01%p");
    QTest::newRow("week-revenue") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                  << static_cast<int>(SageSalesMetric::Revenue) << QStringLiteral("281,272,835")
                                  << QStringLiteral("271,204,936") << QStringLiteral("▲ 3.7%");
    QTest::newRow("week-visitors") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                   << static_cast<int>(SageSalesMetric::Visitors) << QStringLiteral("205,400")
                                   << QStringLiteral("201,354") << QStringLiteral("▲ 2.0%");
    QTest::newRow("week-aov") << static_cast<int>(SageSalesPeriod::RecentWeek)
                              << static_cast<int>(SageSalesMetric::AverageOrderValue) << QStringLiteral("39,829")
                              << QStringLiteral("39,448") << QStringLiteral("▲ 1.0%");
    QTest::newRow("week-conversion") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                     << static_cast<int>(SageSalesMetric::ConversionRate) << QStringLiteral("3.20%")
                                     << QStringLiteral("3.16%") << QStringLiteral("▲ 0.04%p");
    QTest::newRow("custom-revenue") << static_cast<int>(SageSalesPeriod::Custom)
                                    << static_cast<int>(SageSalesMetric::Revenue) << QStringLiteral("552,477,772")
                                    << QStringLiteral("526,952,100") << QStringLiteral("▲ 4.8%");
    QTest::newRow("custom-visitors") << static_cast<int>(SageSalesPeriod::Custom)
                                     << static_cast<int>(SageSalesMetric::Visitors) << QStringLiteral("406,754")
                                     << QStringLiteral("393,019") << QStringLiteral("▲ 3.5%");
    QTest::newRow("custom-aov") << static_cast<int>(SageSalesPeriod::Custom)
                                << static_cast<int>(SageSalesMetric::AverageOrderValue) << QStringLiteral("39,641")
                                << QStringLiteral("39,311") << QStringLiteral("▲ 0.8%");
    QTest::newRow("custom-conversion") << static_cast<int>(SageSalesPeriod::Custom)
                                       << static_cast<int>(SageSalesMetric::ConversionRate) << QStringLiteral("3.18%")
                                       << QStringLiteral("3.18%") << QStringLiteral("– 0.00%p");
    QTest::newRow("today-revenue") << static_cast<int>(SageSalesPeriod::Today)
                                   << static_cast<int>(SageSalesMetric::Revenue) << QStringLiteral("16,057,795")
                                   << QStringLiteral("15,089,913") << QStringLiteral("▲ 6.4%");
    QTest::newRow("today-visitors") << static_cast<int>(SageSalesPeriod::Today)
                                    << static_cast<int>(SageSalesMetric::Visitors) << QStringLiteral("11,870")
                                    << QStringLiteral("11,428") << QStringLiteral("▲ 3.9%");
    QTest::newRow("today-aov") << static_cast<int>(SageSalesPeriod::Today)
                               << static_cast<int>(SageSalesMetric::AverageOrderValue) << QStringLiteral("39,677")
                               << QStringLiteral("39,102") << QStringLiteral("▲ 1.5%");
    QTest::newRow("today-conversion") << static_cast<int>(SageSalesPeriod::Today)
                                      << static_cast<int>(SageSalesMetric::ConversionRate) << QStringLiteral("3.19%")
                                      << QStringLiteral("3.14%") << QStringLiteral("▲ 0.05%p");
}

void SageDemoMallSalesSourceTest::designTotalsMatch()
{
    QFETCH(int, period);
    QFETCH(int, metric);
    QFETCH(QString, expectedTotal);
    QFETCH(QString, expectedPreviousTotal);
    QFETCH(QString, expectedDelta);

    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    const SageSalesMetric salesMetric = static_cast<SageSalesMetric>(metric);
    const SageSalesSummary summary(salesMetric, SageSalesBasis{},
                                   designSales(source, static_cast<SageSalesPeriod>(period)), SageSalesPeriodRange());

    QCOMPARE(SageSalesFormatter::formatValue(salesMetric, summary.total()), expectedTotal);
    QCOMPARE(SageSalesFormatter::formatValue(salesMetric, summary.previousTotal()), expectedPreviousTotal);
    QCOMPARE(SageSalesFormatter::formatDelta(salesMetric, summary.totalChange()), expectedDelta);
}

void SageDemoMallSalesSourceTest::designMallValuesMatch_data()
{
    QTest::addColumn<int>("period");
    QTest::addColumn<int>("metric");
    QTest::addColumn<int>("rankIndex");
    QTest::addColumn<int>("mall");
    QTest::addColumn<QString>("expectedValue");
    QTest::addColumn<QString>("expectedPreviousValue");
    QTest::addColumn<QString>("expectedDelta");
    QTest::addColumn<QString>("expectedShare");

    QTest::newRow("month-revenue-1") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                     << static_cast<int>(SageSalesMetric::Revenue) << 0
                                     << static_cast<int>(SageMall::Naver) << QStringLiteral("626,226,402")
                                     << QStringLiteral("551,950,655") << QStringLiteral("▲ 13.5%")
                                     << QStringLiteral("54.4%");
    QTest::newRow("month-revenue-2") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                     << static_cast<int>(SageSalesMetric::Revenue) << 1
                                     << static_cast<int>(SageMall::Coupang) << QStringLiteral("378,422,560")
                                     << QStringLiteral("367,505,469") << QStringLiteral("▲ 3.0%")
                                     << QStringLiteral("32.9%");
    QTest::newRow("month-revenue-3") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                     << static_cast<int>(SageSalesMetric::Revenue) << 2
                                     << static_cast<int>(SageMall::Cafe24) << QStringLiteral("90,918,572")
                                     << QStringLiteral("101,675,507") << QStringLiteral("▼ 10.6%")
                                     << QStringLiteral("7.9%");
    QTest::newRow("month-revenue-4") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                     << static_cast<int>(SageSalesMetric::Revenue) << 3
                                     << static_cast<int>(SageMall::Kurly) << QStringLiteral("56,178,044")
                                     << QStringLiteral("48,699,856") << QStringLiteral("▲ 15.4%")
                                     << QStringLiteral("4.9%");
    QTest::newRow("month-visitors-1") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                      << static_cast<int>(SageSalesMetric::Visitors) << 0
                                      << static_cast<int>(SageMall::Naver) << QStringLiteral("467,533")
                                      << QStringLiteral("411,306") << QStringLiteral("▲ 13.7%")
                                      << QStringLiteral("54.8%");
    QTest::newRow("month-visitors-2") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                      << static_cast<int>(SageSalesMetric::Visitors) << 1
                                      << static_cast<int>(SageMall::Coupang) << QStringLiteral("298,691")
                                      << QStringLiteral("286,113") << QStringLiteral("▲ 4.4%")
                                      << QStringLiteral("35.0%");
    QTest::newRow("month-visitors-3") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                      << static_cast<int>(SageSalesMetric::Visitors) << 2
                                      << static_cast<int>(SageMall::Cafe24) << QStringLiteral("87,285")
                                      << QStringLiteral("95,532") << QStringLiteral("▼ 8.6%")
                                      << QStringLiteral("10.2%");
    QTest::newRow("month-aov-1") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                 << static_cast<int>(SageSalesMetric::AverageOrderValue) << 0
                                 << static_cast<int>(SageMall::Cafe24) << QStringLiteral("58,598")
                                 << QStringLiteral("59,257") << QStringLiteral("▼ 1.1%") << QStringLiteral("+48.3%");
    QTest::newRow("month-aov-2") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                 << static_cast<int>(SageSalesMetric::AverageOrderValue) << 1
                                 << static_cast<int>(SageMall::Naver) << QStringLiteral("46,880")
                                 << QStringLiteral("47,212") << QStringLiteral("▼ 0.7%") << QStringLiteral("+18.6%");
    QTest::newRow("month-aov-3") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                 << static_cast<int>(SageSalesMetric::AverageOrderValue) << 2
                                 << static_cast<int>(SageMall::Coupang) << QStringLiteral("30,968")
                                 << QStringLiteral("31,363") << QStringLiteral("▼ 1.3%") << QStringLiteral("−21.6%");
    QTest::newRow("month-aov-4") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                 << static_cast<int>(SageSalesMetric::AverageOrderValue) << 3
                                 << static_cast<int>(SageMall::Kurly) << QStringLiteral("27,839")
                                 << QStringLiteral("27,817") << QStringLiteral("▲ 0.1%") << QStringLiteral("−29.5%");
    QTest::newRow("month-conversion-1") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                        << static_cast<int>(SageSalesMetric::ConversionRate) << 0
                                        << static_cast<int>(SageMall::Coupang) << QStringLiteral("4.09%")
                                        << QStringLiteral("4.10%") << QStringLiteral("– 0.00%p")
                                        << QStringLiteral("+0.91%p");
    QTest::newRow("month-conversion-2") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                        << static_cast<int>(SageSalesMetric::ConversionRate) << 1
                                        << static_cast<int>(SageMall::Naver) << QStringLiteral("2.86%")
                                        << QStringLiteral("2.84%") << QStringLiteral("▲ 0.01%p")
                                        << QStringLiteral("−0.32%p");
    QTest::newRow("month-conversion-3") << static_cast<int>(SageSalesPeriod::RecentMonth)
                                        << static_cast<int>(SageSalesMetric::ConversionRate) << 2
                                        << static_cast<int>(SageMall::Cafe24) << QStringLiteral("1.78%")
                                        << QStringLiteral("1.80%") << QStringLiteral("▼ 0.02%p")
                                        << QStringLiteral("−1.40%p");
    QTest::newRow("week-revenue-1") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                    << static_cast<int>(SageSalesMetric::Revenue) << 0
                                    << static_cast<int>(SageMall::Naver) << QStringLiteral("161,452,997")
                                    << QStringLiteral("143,610,417") << QStringLiteral("▲ 12.4%")
                                    << QStringLiteral("57.4%");
    QTest::newRow("week-revenue-2") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                    << static_cast<int>(SageSalesMetric::Revenue) << 1
                                    << static_cast<int>(SageMall::Coupang) << QStringLiteral("86,084,075")
                                    << QStringLiteral("92,918,501") << QStringLiteral("▼ 7.4%")
                                    << QStringLiteral("30.6%");
    QTest::newRow("week-revenue-3") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                    << static_cast<int>(SageSalesMetric::Revenue) << 2
                                    << static_cast<int>(SageMall::Cafe24) << QStringLiteral("20,386,568")
                                    << QStringLiteral("20,645,629") << QStringLiteral("▼ 1.3%")
                                    << QStringLiteral("7.2%");
    QTest::newRow("week-revenue-4") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                    << static_cast<int>(SageSalesMetric::Revenue) << 3
                                    << static_cast<int>(SageMall::Kurly) << QStringLiteral("13,349,196")
                                    << QStringLiteral("14,030,390") << QStringLiteral("▼ 4.9%")
                                    << QStringLiteral("4.7%");
    QTest::newRow("week-visitors-1") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                     << static_cast<int>(SageSalesMetric::Visitors) << 0
                                     << static_cast<int>(SageMall::Naver) << QStringLiteral("115,801")
                                     << QStringLiteral("111,452") << QStringLiteral("▲ 3.9%")
                                     << QStringLiteral("56.4%");
    QTest::newRow("week-visitors-2") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                     << static_cast<int>(SageSalesMetric::Visitors) << 1
                                     << static_cast<int>(SageMall::Coupang) << QStringLiteral("70,079")
                                     << QStringLiteral("70,447") << QStringLiteral("▼ 0.5%") << QStringLiteral("34.1%");
    QTest::newRow("week-visitors-3") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                     << static_cast<int>(SageSalesMetric::Visitors) << 2
                                     << static_cast<int>(SageMall::Cafe24) << QStringLiteral("19,520")
                                     << QStringLiteral("19,454") << QStringLiteral("▲ 0.3%") << QStringLiteral("9.5%");
    QTest::newRow("week-aov-1") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                << static_cast<int>(SageSalesMetric::AverageOrderValue) << 0
                                << static_cast<int>(SageMall::Cafe24) << QStringLiteral("58,686")
                                << QStringLiteral("59,019") << QStringLiteral("▼ 0.6%") << QStringLiteral("+47.3%");
    QTest::newRow("week-aov-2") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                << static_cast<int>(SageSalesMetric::AverageOrderValue) << 1
                                << static_cast<int>(SageMall::Naver) << QStringLiteral("47,344")
                                << QStringLiteral("46,487") << QStringLiteral("▲ 1.8%") << QStringLiteral("+18.9%");
    QTest::newRow("week-aov-3") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                << static_cast<int>(SageSalesMetric::AverageOrderValue) << 2
                                << static_cast<int>(SageMall::Coupang) << QStringLiteral("30,566")
                                << QStringLiteral("31,673") << QStringLiteral("▼ 3.5%") << QStringLiteral("−23.3%");
    QTest::newRow("week-aov-4") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                << static_cast<int>(SageSalesMetric::AverageOrderValue) << 3
                                << static_cast<int>(SageMall::Kurly) << QStringLiteral("27,350")
                                << QStringLiteral("27,937") << QStringLiteral("▼ 2.1%") << QStringLiteral("−31.3%");
    QTest::newRow("week-conversion-1") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                       << static_cast<int>(SageSalesMetric::ConversionRate) << 0
                                       << static_cast<int>(SageMall::Coupang) << QStringLiteral("4.02%")
                                       << QStringLiteral("4.16%") << QStringLiteral("▼ 0.15%p")
                                       << QStringLiteral("+0.82%p");
    QTest::newRow("week-conversion-2") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                       << static_cast<int>(SageSalesMetric::ConversionRate) << 1
                                       << static_cast<int>(SageMall::Naver) << QStringLiteral("2.94%")
                                       << QStringLiteral("2.77%") << QStringLiteral("▲ 0.17%p")
                                       << QStringLiteral("−0.26%p");
    QTest::newRow("week-conversion-3") << static_cast<int>(SageSalesPeriod::RecentWeek)
                                       << static_cast<int>(SageSalesMetric::ConversionRate) << 2
                                       << static_cast<int>(SageMall::Cafe24) << QStringLiteral("1.78%")
                                       << QStringLiteral("1.80%") << QStringLiteral("▼ 0.02%p")
                                       << QStringLiteral("−1.42%p");
    QTest::newRow("custom-revenue-1") << static_cast<int>(SageSalesPeriod::Custom)
                                      << static_cast<int>(SageSalesMetric::Revenue) << 0
                                      << static_cast<int>(SageMall::Naver) << QStringLiteral("305,063,414")
                                      << QStringLiteral("282,863,321") << QStringLiteral("▲ 7.8%")
                                      << QStringLiteral("55.2%");
    QTest::newRow("custom-revenue-2") << static_cast<int>(SageSalesPeriod::Custom)
                                      << static_cast<int>(SageSalesMetric::Revenue) << 1
                                      << static_cast<int>(SageMall::Coupang) << QStringLiteral("179,002,575")
                                      << QStringLiteral("174,675,339") << QStringLiteral("▲ 2.5%")
                                      << QStringLiteral("32.4%");
    QTest::newRow("custom-revenue-3") << static_cast<int>(SageSalesPeriod::Custom)
                                      << static_cast<int>(SageSalesMetric::Revenue) << 2
                                      << static_cast<int>(SageMall::Cafe24) << QStringLiteral("41,032,197")
                                      << QStringLiteral("43,722,958") << QStringLiteral("▼ 6.2%")
                                      << QStringLiteral("7.4%");
    QTest::newRow("custom-revenue-4") << static_cast<int>(SageSalesPeriod::Custom)
                                      << static_cast<int>(SageSalesMetric::Revenue) << 3
                                      << static_cast<int>(SageMall::Kurly) << QStringLiteral("27,379,585")
                                      << QStringLiteral("25,690,482") << QStringLiteral("▲ 6.6%")
                                      << QStringLiteral("5.0%");
    QTest::newRow("custom-visitors-1") << static_cast<int>(SageSalesPeriod::Custom)
                                       << static_cast<int>(SageSalesMetric::Visitors) << 0
                                       << static_cast<int>(SageMall::Naver) << QStringLiteral("227,254")
                                       << QStringLiteral("211,521") << QStringLiteral("▲ 7.4%")
                                       << QStringLiteral("55.9%");
    QTest::newRow("custom-visitors-2") << static_cast<int>(SageSalesPeriod::Custom)
                                       << static_cast<int>(SageSalesMetric::Visitors) << 1
                                       << static_cast<int>(SageMall::Coupang) << QStringLiteral("140,526")
                                       << QStringLiteral("139,642") << QStringLiteral("▲ 0.6%")
                                       << QStringLiteral("34.5%");
    QTest::newRow("custom-visitors-3") << static_cast<int>(SageSalesPeriod::Custom)
                                       << static_cast<int>(SageSalesMetric::Visitors) << 2
                                       << static_cast<int>(SageMall::Cafe24) << QStringLiteral("38,975")
                                       << QStringLiteral("41,856") << QStringLiteral("▼ 6.9%")
                                       << QStringLiteral("9.6%");
    QTest::newRow("custom-aov-1") << static_cast<int>(SageSalesPeriod::Custom)
                                  << static_cast<int>(SageSalesMetric::AverageOrderValue) << 0
                                  << static_cast<int>(SageMall::Cafe24) << QStringLiteral("58,853")
                                  << QStringLiteral("58,558") << QStringLiteral("▲ 0.5%") << QStringLiteral("+48.5%");
    QTest::newRow("custom-aov-2") << static_cast<int>(SageSalesPeriod::Custom)
                                  << static_cast<int>(SageSalesMetric::AverageOrderValue) << 1
                                  << static_cast<int>(SageMall::Naver) << QStringLiteral("46,937")
                                  << QStringLiteral("46,757") << QStringLiteral("▲ 0.4%") << QStringLiteral("+18.4%");
    QTest::newRow("custom-aov-3") << static_cast<int>(SageSalesPeriod::Custom)
                                  << static_cast<int>(SageSalesMetric::AverageOrderValue) << 2
                                  << static_cast<int>(SageMall::Coupang) << QStringLiteral("31,131")
                                  << QStringLiteral("30,668") << QStringLiteral("▲ 1.5%") << QStringLiteral("−21.5%");
    QTest::newRow("custom-aov-4") << static_cast<int>(SageSalesPeriod::Custom)
                                  << static_cast<int>(SageSalesMetric::AverageOrderValue) << 3
                                  << static_cast<int>(SageMall::Kurly) << QStringLiteral("27,648")
                                  << QStringLiteral("28,146") << QStringLiteral("▼ 1.8%") << QStringLiteral("−30.3%");
    QTest::newRow("custom-conversion-1") << static_cast<int>(SageSalesPeriod::Custom)
                                         << static_cast<int>(SageSalesMetric::ConversionRate) << 0
                                         << static_cast<int>(SageMall::Coupang) << QStringLiteral("4.09%")
                                         << QStringLiteral("4.08%") << QStringLiteral("▲ 0.01%p")
                                         << QStringLiteral("+0.91%p");
    QTest::newRow("custom-conversion-2") << static_cast<int>(SageSalesPeriod::Custom)
                                         << static_cast<int>(SageSalesMetric::ConversionRate) << 1
                                         << static_cast<int>(SageMall::Naver) << QStringLiteral("2.86%")
                                         << QStringLiteral("2.86%") << QStringLiteral("– 0.00%p")
                                         << QStringLiteral("−0.32%p");
    QTest::newRow("custom-conversion-3") << static_cast<int>(SageSalesPeriod::Custom)
                                         << static_cast<int>(SageSalesMetric::ConversionRate) << 2
                                         << static_cast<int>(SageMall::Cafe24) << QStringLiteral("1.79%")
                                         << QStringLiteral("1.78%") << QStringLiteral("– 0.00%p")
                                         << QStringLiteral("−1.39%p");
    QTest::newRow("today-revenue-1") << static_cast<int>(SageSalesPeriod::Today)
                                     << static_cast<int>(SageSalesMetric::Revenue) << 0
                                     << static_cast<int>(SageMall::Naver) << QStringLiteral("9,003,610")
                                     << QStringLiteral("8,455,646") << QStringLiteral("▲ 6.5%")
                                     << QStringLiteral("56.1%");
    QTest::newRow("today-revenue-2") << static_cast<int>(SageSalesPeriod::Today)
                                     << static_cast<int>(SageSalesMetric::Revenue) << 1
                                     << static_cast<int>(SageMall::Coupang) << QStringLiteral("5,243,078")
                                     << QStringLiteral("4,742,131") << QStringLiteral("▲ 10.6%")
                                     << QStringLiteral("32.7%");
    QTest::newRow("today-revenue-3") << static_cast<int>(SageSalesPeriod::Today)
                                     << static_cast<int>(SageSalesMetric::Revenue) << 2
                                     << static_cast<int>(SageMall::Cafe24) << QStringLiteral("1,122,210")
                                     << QStringLiteral("1,134,766") << QStringLiteral("▼ 1.1%")
                                     << QStringLiteral("7.0%");
    QTest::newRow("today-revenue-4") << static_cast<int>(SageSalesPeriod::Today)
                                     << static_cast<int>(SageSalesMetric::Revenue) << 3
                                     << static_cast<int>(SageMall::Kurly) << QStringLiteral("688,897")
                                     << QStringLiteral("757,370") << QStringLiteral("▼ 9.0%") << QStringLiteral("4.3%");
    QTest::newRow("today-visitors-1") << static_cast<int>(SageSalesPeriod::Today)
                                      << static_cast<int>(SageSalesMetric::Visitors) << 0
                                      << static_cast<int>(SageMall::Naver) << QStringLiteral("6,693")
                                      << QStringLiteral("6,197") << QStringLiteral("▲ 8.0%") << QStringLiteral("56.4%");
    QTest::newRow("today-visitors-2") << static_cast<int>(SageSalesPeriod::Today)
                                      << static_cast<int>(SageSalesMetric::Visitors) << 1
                                      << static_cast<int>(SageMall::Coupang) << QStringLiteral("4,004")
                                      << QStringLiteral("4,086") << QStringLiteral("▼ 2.0%") << QStringLiteral("33.7%");
    QTest::newRow("today-visitors-3") << static_cast<int>(SageSalesPeriod::Today)
                                      << static_cast<int>(SageSalesMetric::Visitors) << 2
                                      << static_cast<int>(SageMall::Cafe24) << QStringLiteral("1,173")
                                      << QStringLiteral("1,145") << QStringLiteral("▲ 2.4%") << QStringLiteral("9.9%");
    QTest::newRow("today-aov-1") << static_cast<int>(SageSalesPeriod::Today)
                                 << static_cast<int>(SageSalesMetric::AverageOrderValue) << 0
                                 << static_cast<int>(SageMall::Cafe24) << QStringLiteral("56,233")
                                 << QStringLiteral("57,700") << QStringLiteral("▼ 2.5%") << QStringLiteral("+41.7%");
    QTest::newRow("today-aov-2") << static_cast<int>(SageSalesPeriod::Today)
                                 << static_cast<int>(SageSalesMetric::AverageOrderValue) << 1
                                 << static_cast<int>(SageMall::Naver) << QStringLiteral("45,980")
                                 << QStringLiteral("46,026") << QStringLiteral("▼ 0.1%") << QStringLiteral("+15.9%");
    QTest::newRow("today-aov-3") << static_cast<int>(SageSalesPeriod::Today)
                                 << static_cast<int>(SageSalesMetric::AverageOrderValue) << 2
                                 << static_cast<int>(SageMall::Coupang) << QStringLiteral("32,099")
                                 << QStringLiteral("30,462") << QStringLiteral("▲ 5.4%") << QStringLiteral("−19.1%");
    QTest::newRow("today-aov-4") << static_cast<int>(SageSalesPeriod::Today)
                                 << static_cast<int>(SageSalesMetric::AverageOrderValue) << 3
                                 << static_cast<int>(SageMall::Kurly) << QStringLiteral("26,905")
                                 << QStringLiteral("28,205") << QStringLiteral("▼ 4.6%") << QStringLiteral("−32.2%");
    QTest::newRow("today-conversion-1") << static_cast<int>(SageSalesPeriod::Today)
                                        << static_cast<int>(SageSalesMetric::ConversionRate) << 0
                                        << static_cast<int>(SageMall::Coupang) << QStringLiteral("4.08%")
                                        << QStringLiteral("3.81%") << QStringLiteral("▲ 0.27%p")
                                        << QStringLiteral("+0.89%p");
    QTest::newRow("today-conversion-2") << static_cast<int>(SageSalesPeriod::Today)
                                        << static_cast<int>(SageSalesMetric::ConversionRate) << 1
                                        << static_cast<int>(SageMall::Naver) << QStringLiteral("2.93%")
                                        << QStringLiteral("2.96%") << QStringLiteral("▼ 0.04%p")
                                        << QStringLiteral("−0.27%p");
    QTest::newRow("today-conversion-3") << static_cast<int>(SageSalesPeriod::Today)
                                        << static_cast<int>(SageSalesMetric::ConversionRate) << 2
                                        << static_cast<int>(SageMall::Cafe24) << QStringLiteral("1.70%")
                                        << QStringLiteral("1.72%") << QStringLiteral("▼ 0.02%p")
                                        << QStringLiteral("−1.49%p");
}

void SageDemoMallSalesSourceTest::designMallValuesMatch()
{
    QFETCH(int, period);
    QFETCH(int, metric);
    QFETCH(int, rankIndex);
    QFETCH(int, mall);
    QFETCH(QString, expectedValue);
    QFETCH(QString, expectedPreviousValue);
    QFETCH(QString, expectedDelta);
    QFETCH(QString, expectedShare);

    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    const SageSalesMetric salesMetric = static_cast<SageSalesMetric>(metric);
    const SageSalesSummary summary(salesMetric, SageSalesBasis{},
                                   designSales(source, static_cast<SageSalesPeriod>(period)), SageSalesPeriodRange());
    const SageSalesSummaryEntry& entry = summary.rankedEntries().at(rankIndex);
    const QString share = SageSalesSummary::isAdditiveMetric(salesMetric)
                              ? SageSalesFormatter::formatSharePercent(entry.m_sharePercent)
                              : SageSalesFormatter::formatDifference(salesMetric, entry.m_differenceFromTotal);

    QCOMPARE(entry.m_mall, static_cast<SageMall>(mall));
    QCOMPARE(entry.m_rank, rankIndex + 1);
    QCOMPARE(SageSalesFormatter::formatValue(salesMetric, entry.m_value), expectedValue);
    QCOMPARE(SageSalesFormatter::formatValue(salesMetric, entry.m_previousValue), expectedPreviousValue);
    QCOMPARE(SageSalesFormatter::formatDelta(salesMetric, entry.m_change), expectedDelta);
    QCOMPARE(share, expectedShare);
}

void SageDemoMallSalesSourceTest::firstDesignDayMatchesRandomSequence()
{
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromCustomDays(QDate(2026, 8, 8), QDate(2026, 10, 7));

    const SageMallSalesDto sales = source.demoSales(makeRequest(SageMall::Naver, range));

    QCOMPARE(sales.m_currentBins.size(), 61);
    QCOMPARE(sales.m_currentBins.first().m_visitors, 14145.315889247868);
    QCOMPARE(sales.m_currentBins.first().m_productOrders, 379.46347049240904);
    QCOMPARE(sales.m_currentBins.first().m_paidProductAmount, 16744526.224796902);
    QCOMPARE(sales.m_currentBins.last().m_visitors, 16409.675160790754);
    QCOMPARE(sales.m_currentBins.last().m_productOrders, 467.8327928009665);
    QCOMPARE(sales.m_currentBins.last().m_paidProductAmount, 21511067.315754928);
}

void SageDemoMallSalesSourceTest::kurlyDoesNotProvideVisitors()
{
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);

    const SageMallSalesDto sales =
        source.demoSales(makeRequest(SageMall::Kurly, designRange(SageSalesPeriod::RecentWeek)));

    QCOMPARE(sales.m_isVisitorsProvided, false);
    QCOMPARE(sales.m_currentBins.first().m_visitors, 0.0);
    QVERIFY(sales.m_currentBins.first().m_paidProductAmount > 0.0);
}

void SageDemoMallSalesSourceTest::todayHasOneBinPerHourUntilNow()
{
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);

    const SageMallSalesDto sales = source.demoSales(makeRequest(SageMall::Naver, designRange(SageSalesPeriod::Today)));
    const SageMallSalesDto fullHourSales = source.demoSales(makeRequest(
        SageMall::Naver, SageSalesPeriodRange::fromToday(SAGE_TEST_DESIGN_REFERENCE_DATE, QTime(9, 0), QTime(14, 0))));

    QCOMPARE(sales.m_currentBins.size(), 15);
    QCOMPARE(sales.m_previousBins.size(), 15);
    QCOMPARE(fullHourSales.m_currentBins.size(), 6);
}

void SageDemoMallSalesSourceTest::todayOnTheHourKeepsCurrentHourLikeDesign()
{
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);

    const SageMallSalesDto sales = source.demoSales(makeRequest(
        SageMall::Naver, SageSalesPeriodRange::fromToday(SAGE_TEST_DESIGN_REFERENCE_DATE, QTime(0, 0), QTime(14, 0))));
    const SageMallSalesDto lateStartSales = source.demoSales(makeRequest(
        SageMall::Naver, SageSalesPeriodRange::fromToday(SAGE_TEST_DESIGN_REFERENCE_DATE, QTime(9, 0), QTime(14, 0))));

    QCOMPARE(sales.m_currentBins.size(), 15);
    QCOMPARE(sales.m_previousBins.size(), 15);
    QCOMPARE(sales.m_currentBins.last().m_visitors, 42.25082474954429);
    QCOMPARE(sales.m_currentBins.last().m_productOrders, 1.1089409924543845);
    QCOMPARE(sales.m_currentBins.last().m_paidProductAmount, 50989.38061837605);
    QCOMPARE(sales.m_previousBins.last().m_visitors, 39.11802553217399);
    QCOMPARE(sales.m_previousBins.last().m_productOrders, 1.0459567653361777);
    QCOMPARE(sales.m_previousBins.last().m_paidProductAmount, 48141.39763533324);
    QCOMPARE(lateStartSales.m_currentBins.first().m_visitors, 708.7235119278397);
    QCOMPARE(lateStartSales.m_currentBins.first().m_productOrders, 21.406569515463797);
    QCOMPARE(lateStartSales.m_currentBins.first().m_paidProductAmount, 984279.3513673883);
}

void SageDemoMallSalesSourceTest::todaySelectedHoursMatchDesign()
{
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    const SageSalesPeriodRange range =
        SageSalesPeriodRange::fromTodayHours(SAGE_TEST_DESIGN_REFERENCE_DATE, QTime(9, 0), QTime(13, 0));

    const SageMallSalesDto sales = source.demoSales(makeRequest(SageMall::Naver, range));

    QCOMPARE(sales.m_currentBins.size(), 4);
    QCOMPARE(sales.m_previousBins.size(), 4);
    QCOMPARE(sales.m_currentBins.first().m_visitors, 708.7235119278397);
    QCOMPARE(sales.m_currentBins.first().m_productOrders, 21.406569515463797);
    QCOMPARE(sales.m_currentBins.first().m_paidProductAmount, 984279.3513673883);
    QCOMPARE(sales.m_currentBins.last().m_visitors, 981.3094780539319);
    QCOMPARE(sales.m_currentBins.last().m_productOrders, 29.63772017326427);
    QCOMPARE(sales.m_currentBins.last().m_paidProductAmount, 1362749.6907935403);
    QCOMPARE(sales.m_previousBins.last().m_visitors, 908.5476897795247);
    QCOMPARE(sales.m_previousBins.last().m_productOrders, 24.230078353869697);
    QCOMPARE(sales.m_previousBins.last().m_paidProductAmount, 1115218.0237526456);

    const QList<QString> designRevenues = {QStringLiteral("4,805,497"), QStringLiteral("2,731,131"),
                                           QStringLiteral("563,728"), QStringLiteral("339,581")};
    for (int mallIndex = 0; mallIndex < SAGE_MALLS.size(); ++mallIndex) {
        const SageMallSalesDto mallSales = source.demoSales(makeRequest(SAGE_MALLS.at(mallIndex), range));
        double revenue = 0.0;
        for (const SageSalesBinDto& bin : mallSales.m_currentBins) {
            revenue += bin.m_paidProductAmount;
        }
        QCOMPARE(SageSalesFormatter::formatNumber(SageSalesMetric::Revenue, revenue), designRevenues.at(mallIndex));
    }
}

void SageDemoMallSalesSourceTest::todayEndOnTheHourDiffersFromCurrentTime()
{
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);

    const SageMallSalesDto hourSales = source.demoSales(
        makeRequest(SageMall::Naver,
                    SageSalesPeriodRange::fromTodayHours(SAGE_TEST_DESIGN_REFERENCE_DATE, QTime(0, 0), QTime(14, 0))));
    const SageMallSalesDto currentSales = source.demoSales(makeRequest(
        SageMall::Naver, SageSalesPeriodRange::fromToday(SAGE_TEST_DESIGN_REFERENCE_DATE, QTime(0, 0), QTime(14, 0))));

    QCOMPARE(hourSales.m_currentBins.size(), 14);
    QCOMPARE(currentSales.m_currentBins.size(), 15);
    QCOMPARE(hourSales.m_currentBins.last().m_paidProductAmount, currentSales.m_currentBins.at(13).m_paidProductAmount);
}

void SageDemoMallSalesSourceTest::historyDaysDoNotChangeRecentDays()
{
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    const SageSalesPeriodRange longRange = SageSalesPeriodRange::fromCustomDays(QDate(2025, 10, 7), QDate(2026, 10, 6));

    const SageMallSalesDto monthSales =
        source.demoSales(makeRequest(SageMall::Coupang, designRange(SageSalesPeriod::RecentMonth)));
    const SageMallSalesDto longSales = source.demoSales(makeRequest(SageMall::Coupang, longRange));
    const SageMallSalesDto repeatedSales = source.demoSales(makeRequest(SageMall::Coupang, longRange));

    QCOMPARE(longSales.m_currentBins.size(), 365);
    QCOMPARE(longSales.m_previousBins.size(), 365);
    const QList<SageSalesBinDto> recentBins = longSales.m_currentBins.mid(longSales.m_currentBins.size() - 30);
    for (int index = 0; index < recentBins.size(); ++index) {
        QCOMPARE(recentBins.at(index).m_paidProductAmount, monthSales.m_currentBins.at(index).m_paidProductAmount);
    }
    QCOMPARE(repeatedSales.m_previousBins.first().m_paidProductAmount,
             longSales.m_previousBins.first().m_paidProductAmount);
}

void SageDemoMallSalesSourceTest::historyDaysStayPositiveForTwoYears()
{
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromCustomDays(
        SAGE_TEST_DESIGN_REFERENCE_DATE.addDays(-365), SAGE_TEST_DESIGN_REFERENCE_DATE);

    for (const SageMall mall : SAGE_MALLS) {
        const SageMallSalesDto sales = source.demoSales(makeRequest(mall, range));
        QCOMPARE(range.previousFirstDate(), SAGE_TEST_DESIGN_REFERENCE_DATE.addDays(-731));
        const QList<SageSalesBinDto> bins = sales.m_previousBins + sales.m_currentBins;
        QCOMPARE(bins.size(), 732);
        for (const SageSalesBinDto& bin : bins) {
            if (sales.m_isVisitorsProvided) {
                QVERIFY(bin.m_visitors > 0.0);
            }
            QVERIFY(bin.m_productOrders > 0.0);
            QVERIFY(bin.m_paidProductAmount > 0.0);
        }
    }
}

void SageDemoMallSalesSourceTest::demoValuesDoNotDependOnBasis()
{
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);

    for (const SageSalesPeriod period : {SageSalesPeriod::Today, SageSalesPeriod::RecentMonth}) {
        const QList<SageMallSalesDto> salesList = designSales(source, period);
        for (const SageMallSalesDto& sales : salesList) {
            const QList<SageSalesBinDto> bins = sales.m_previousBins + sales.m_currentBins;
            for (const SageSalesBinDto& bin : bins) {
                QCOMPARE(bin.m_refundedProductOrders, 0.0);
                QCOMPARE(bin.m_refundedProductAmount, 0.0);
                QCOMPARE(bin.m_shippingFee, 0.0);
            }
        }
        for (const SageSalesMetric metric : SAGE_SALES_METRICS) {
            const SageSalesSummary initialSummary(metric, SageSalesBasis{}, salesList, SageSalesPeriodRange());
            for (const bool isRefundDeducted : {true, false}) {
                for (const bool isShippingFeeIncluded : {true, false}) {
                    SageSalesBasis basis;
                    basis.m_isRefundDeducted = isRefundDeducted;
                    basis.m_isShippingFeeIncluded = isShippingFeeIncluded;
                    const SageSalesSummary summary(metric, basis, salesList, SageSalesPeriodRange());
                    QCOMPARE(summary.total(), initialSummary.total());
                    QCOMPARE(summary.previousTotal(), initialSummary.previousTotal());
                }
            }
        }
    }
}

void SageDemoMallSalesSourceTest::responseDelaySkipsUnlinkedMalls()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=normal\n\n[coupang]\ndemo_state=unlinked\n\n"
                                "[cafe24]\ndemo_state=normal\n\n[kurly]\ndemo_state=normal\n"));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);

    QCOMPARE(source.responseDelayMs(SageMall::Naver), 600);
    QCOMPARE(source.responseDelayMs(SageMall::Cafe24), 950);
    QCOMPARE(source.responseDelayMs(SageMall::Kurly), 1300);
}

void SageDemoMallSalesSourceTest::responseDelaySkipsMallsLinkedOnlyByCredentials()
{
    QVERIFY(writeIni(iniPath(), "[naver]\nclient_id=client-1\nclient_secret=secret-1\n\n"
                                "[coupang]\ndemo_state=normal\n\n[cafe24]\ndemo_state=normal\n"));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);

    QVERIFY(settingsRepository.isLinked(SageMall::Naver));
    QCOMPARE(source.responseDelayMs(SageMall::Coupang), 600);
    QCOMPARE(source.responseDelayMs(SageMall::Cafe24), 950);
}

void SageDemoMallSalesSourceTest::normalStateRespondsAfterDelay()
{
    QVERIFY(writeIni(iniPath(), SAGE_TEST_ALL_NORMAL_INI));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QElapsedTimer timer;
    timer.start();

    const bool isFetched = source.fetchMallSales(
        makeRequest(SageMall::Naver, designRange(SageSalesPeriod::RecentWeek)), []() { return false; }, sales, error);

    QCOMPARE(isFetched, true);
    QVERIFY(timer.elapsed() >= 600);
    QCOMPARE(sales.m_mall, SageMall::Naver);
    QCOMPARE(sales.m_currentBins.size(), 7);
    QVERIFY(error.m_cause.isEmpty());
}

void SageDemoMallSalesSourceTest::errorStateFailsWithCause()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=error\n"));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    const bool isFetched = source.fetchMallSales(
        makeRequest(SageMall::Naver, designRange(SageSalesPeriod::RecentWeek)), []() { return false; }, sales, error);

    QCOMPARE(isFetched, false);
    QCOMPARE(error.m_cause, QStringLiteral("인증 만료 (HTTP 401)"));
    QVERIFY(error.m_serverResponse.isEmpty());
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Missing);
}

void SageDemoMallSalesSourceTest::loadingStateWaitsUntilCanceled()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=loading\n"));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QElapsedTimer timer;
    timer.start();

    const bool isFetched = source.fetchMallSales(
        makeRequest(SageMall::Naver, designRange(SageSalesPeriod::RecentWeek)),
        [&timer]() { return timer.elapsed() >= 2000; }, sales, error);

    QCOMPARE(isFetched, false);
    QVERIFY(timer.elapsed() >= 2000);
    QVERIFY(!error.m_cause.isEmpty());
}

void SageDemoMallSalesSourceTest::unlinkedStateFailsWithoutWaiting()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=unlinked\n"));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QElapsedTimer timer;
    timer.start();

    const bool isFetched = source.fetchMallSales(
        makeRequest(SageMall::Naver, designRange(SageSalesPeriod::RecentWeek)), []() { return false; }, sales, error);

    QCOMPARE(isFetched, false);
    QVERIFY(timer.elapsed() < 600);
    QCOMPARE(error.m_cause, QStringLiteral("연동 정보가 없는 쇼핑몰입니다."));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QCOMPARE(error.m_detail, QStringLiteral("Mall=naver"));
}

void SageDemoMallSalesSourceTest::cancelStopsWaiting()
{
    QVERIFY(writeIni(iniPath(), SAGE_TEST_ALL_NORMAL_INI));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;
    QElapsedTimer timer;
    timer.start();

    const bool isFetched = source.fetchMallSales(
        makeRequest(SageMall::Kurly, designRange(SageSalesPeriod::RecentWeek)),
        [&timer]() { return timer.elapsed() >= 100; }, sales, error);

    QCOMPARE(isFetched, false);
    QVERIFY(timer.elapsed() < 1650);
    QVERIFY(!error.m_cause.isEmpty());
}

void SageDemoMallSalesSourceTest::fetchUsesDateAtRequestTime()
{
    QVERIFY(writeIni(iniPath(), SAGE_TEST_ALL_NORMAL_INI));
    const SageMallSettingsRepository settingsRepository(iniPath());
    QDateTime now = designNow();
    const SageDemoMallSalesSource source(settingsRepository, [&now]() { return now; });
    const SageSalesPeriodRange nextDayRange =
        SageSalesPeriodRange::fromToday(QDate(2026, 10, 8), QTime(0, 0), QTime(0, 30));
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    const bool isFetchedBeforeMidnight =
        source.fetchMallSales(makeRequest(SageMall::Naver, nextDayRange), []() { return false; }, sales, error);
    now = QDateTime(QDate(2026, 10, 8), QTime(0, 30), kstTimeZone());
    error.m_cause.clear();
    const bool isFetchedAfterMidnight =
        source.fetchMallSales(makeRequest(SageMall::Naver, nextDayRange), []() { return false; }, sales, error);

    QCOMPARE(isFetchedBeforeMidnight, false);
    QCOMPARE(isFetchedAfterMidnight, true);
    QVERIFY(error.m_cause.isEmpty());
    QCOMPARE(sales.m_currentBins.size(), 1);
}

void SageDemoMallSalesSourceTest::everyMallDeductsAllRefunds()
{
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageDemoMallSalesSource source(settingsRepository, designNow);

    for (const SageMall mall : SAGE_MALLS) {
        QVERIFY(source.canDeductAllRefunds(mall));
    }
}

QString SageDemoMallSalesSourceTest::iniPath() const
{
    return QDir(m_tempDir.path()).filePath(QString::fromLatin1(QTest::currentTestFunction()));
}

QTEST_GUILESS_MAIN(SageDemoMallSalesSourceTest)

#include "SageDemoMallSalesSourceTest.moc"
