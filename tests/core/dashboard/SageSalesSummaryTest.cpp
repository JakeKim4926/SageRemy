#include "core/dashboard/SageSalesSummary.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"

#include <QDate>
#include <QList>
#include <QObject>
#include <QTest>
#include <QTime>

namespace {

SageSalesBinDto makeBin(double visitors, double orders, double revenue)
{
    SageSalesBinDto bin;
    bin.m_visitors = visitors;
    bin.m_productOrders = orders;
    bin.m_paidProductAmount = revenue;
    return bin;
}

SageSalesBinDto makeRefundBin(double visitors, double productOrders, double refundedProductOrders,
                              double paidProductAmount, double refundedProductAmount, double shippingFee)
{
    SageSalesBinDto bin;
    bin.m_visitors = visitors;
    bin.m_productOrders = productOrders;
    bin.m_refundedProductOrders = refundedProductOrders;
    bin.m_paidProductAmount = paidProductAmount;
    bin.m_refundedProductAmount = refundedProductAmount;
    bin.m_shippingFee = shippingFee;
    return bin;
}

SageSalesBasis makeBasis(bool isRefundDeducted, bool isShippingFeeIncluded)
{
    SageSalesBasis basis;
    basis.m_isRefundDeducted = isRefundDeducted;
    basis.m_isShippingFeeIncluded = isShippingFeeIncluded;
    return basis;
}

SageMallSalesDto makeSales(SageMall mall, const QList<SageSalesBinDto>& currentBins,
                           const QList<SageSalesBinDto>& previousBins, bool isVisitorsProvided = true)
{
    SageMallSalesDto sales;
    sales.m_mall = mall;
    sales.m_currentBins = currentBins;
    sales.m_previousBins = previousBins;
    sales.m_isVisitorsProvided = isVisitorsProvided;
    return sales;
}

QList<SageMallSalesDto> sampleSales()
{
    return {
        makeSales(SageMall::Naver, {makeBin(1000.0, 30.0, 1500000.0), makeBin(1000.0, 20.0, 1000000.0)},
                  {makeBin(1000.0, 40.0, 2000000.0)}),
        makeSales(SageMall::Cafe24, {makeBin(500.0, 10.0, 600000.0)}, {makeBin(400.0, 10.0, 500000.0)}),
        makeSales(SageMall::Kurly, {makeBin(0.0, 50.0, 1400000.0)}, {makeBin(0.0, 50.0, 1400000.0)}, false),
    };
}

QList<SageMallSalesDto> refundSales()
{
    return {
        makeSales(SageMall::Naver,
                  {makeRefundBin(600.0, 30.0, 6.0, 600000.0, 150000.0, 60000.0),
                   makeRefundBin(400.0, 20.0, 4.0, 400000.0, 100000.0, 40000.0)},
                  {makeRefundBin(800.0, 32.0, 4.0, 960000.0, 260000.0, 60000.0)}),
    };
}

QList<SageSalesBinDto> hourBins(int completedHourCount, const SageSalesBinDto& completedBin,
                                const SageSalesBinDto& inProgressBin)
{
    QList<SageSalesBinDto> bins;
    for (int hour = 0; hour < completedHourCount; ++hour) {
        bins.append(completedBin);
    }
    bins.append(inProgressBin);
    return bins;
}

QList<SageMallSalesDto> todaySales(int completedHourCount)
{
    return {
        makeSales(SageMall::Cafe24,
                  hourBins(completedHourCount, makeBin(120.0, 3.0, 30000.0), makeBin(10.0, 1.0, 5000.0)),
                  hourBins(completedHourCount, makeBin(100.0, 2.0, 20000.0), makeBin(60.0, 1.0, 9000.0))),
    };
}

SageSalesPeriodRange todayRange(const QTime& startTime, const QTime& currentTime)
{
    return SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), startTime, currentTime);
}

}

class SageSalesSummaryTest : public QObject
{
    Q_OBJECT

private slots:
    void revenueTotalAddsMallsWithData();
    void refundIsDeductedOnlyWhenBasisAndMetricAllow();
    void entriesAreRankedByValueDescending();
    void sharePercentIsValueOverTotal();
    void excludedMallsKeepMallOrder();
    void visitorsMetricsExcludeMallWithoutVisitors();
    void averageOrderValueDividesRevenueByOrders();
    void conversionRateDividesOrdersByVisitors();
    void differenceFromTotalUsesPointsForConversion();
    void changeComparesWithPreviousPeriod();
    void changeIsZeroWithoutPreviousValue();
    void emptyInputHasNoData();
    void shareAndDifferenceAreZeroWhenTotalIsZero();
    void orderMetricsAreZeroWhenAllOrdersAreRefundedAndDeducted();
    void equalValuesKeepMallOrder();
    void seriesHoldsMetricOfEachBin();
    void totalSeriesCombinesIncludedMallsPerBin();
    void metricFollowsBasis_data();
    void metricFollowsBasis();
    void seriesFollowsBasis();
    void basisApplicationFollowsMetric_data();
    void basisApplicationFollowsMetric();
    void visitorsOnTodayCompareCompletedHoursOnly();
    void conversionOnTodayCutsOrdersWithVisitors();
    void revenueOnTodayKeepsMinuteComparison();
    void visitorsOnTheHourKeepAllHours();
    void visitorsInFirstHourKeepValueWithoutChange();
    void visitorsOnSelectedHoursKeepAllHours();
    void visitorsCountCompletedHoursFromStartHour();
    void visitorsKeptDuringRefreshDropReceivedInProgressHour();
};

void SageSalesSummaryTest::revenueTotalAddsMallsWithData()
{
    const SageSalesSummary summary(SageSalesMetric::Revenue, SageSalesBasis{}, sampleSales(), SageSalesPeriodRange());

    QCOMPARE(summary.hasData(), true);
    QCOMPARE(summary.total(), 4500000.0);
    QCOMPARE(summary.previousTotal(), 3900000.0);
}

void SageSalesSummaryTest::entriesAreRankedByValueDescending()
{
    const SageSalesSummary summary(SageSalesMetric::Revenue, SageSalesBasis{}, sampleSales(), SageSalesPeriodRange());
    const QList<SageSalesSummaryEntry>& entries = summary.rankedEntries();

    QCOMPARE(entries.size(), 3);
    QCOMPARE(entries.at(0).m_mall, SageMall::Naver);
    QCOMPARE(entries.at(0).m_rank, 1);
    QCOMPARE(entries.at(1).m_mall, SageMall::Kurly);
    QCOMPARE(entries.at(1).m_rank, 2);
    QCOMPARE(entries.at(2).m_mall, SageMall::Cafe24);
    QCOMPARE(entries.at(2).m_rank, 3);
}

void SageSalesSummaryTest::sharePercentIsValueOverTotal()
{
    const SageSalesSummary summary(SageSalesMetric::Revenue, SageSalesBasis{}, sampleSales(), SageSalesPeriodRange());

    QCOMPARE(summary.rankedEntries().at(0).m_sharePercent, 2500000.0 / 4500000.0 * 100.0);
}

void SageSalesSummaryTest::excludedMallsKeepMallOrder()
{
    const SageSalesSummary summary(SageSalesMetric::Revenue, SageSalesBasis{}, sampleSales(), SageSalesPeriodRange());

    QCOMPARE(summary.excludedMalls(), QList<SageMall>({SageMall::Coupang}));
}

void SageSalesSummaryTest::visitorsMetricsExcludeMallWithoutVisitors()
{
    const SageSalesSummary visitorsSummary(SageSalesMetric::Visitors, SageSalesBasis{}, sampleSales(),
                                           SageSalesPeriodRange());
    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, sampleSales(),
                                             SageSalesPeriodRange());

    QCOMPARE(visitorsSummary.total(), 2500.0);
    QCOMPARE(visitorsSummary.excludedMalls(), QList<SageMall>({SageMall::Coupang, SageMall::Kurly}));
    QCOMPARE(conversionSummary.rankedEntries().size(), 2);
    QCOMPARE(conversionSummary.excludedMalls(), QList<SageMall>({SageMall::Coupang, SageMall::Kurly}));
}

void SageSalesSummaryTest::averageOrderValueDividesRevenueByOrders()
{
    const SageSalesSummary summary(SageSalesMetric::AverageOrderValue, SageSalesBasis{}, sampleSales(),
                                   SageSalesPeriodRange());

    QCOMPARE(summary.total(), 4500000.0 / 110.0);
    QCOMPARE(summary.rankedEntries().at(0).m_mall, SageMall::Cafe24);
    QCOMPARE(summary.rankedEntries().at(0).m_value, 60000.0);
    QCOMPARE(summary.excludedMalls(), QList<SageMall>({SageMall::Coupang}));
}

void SageSalesSummaryTest::conversionRateDividesOrdersByVisitors()
{
    const SageSalesSummary summary(SageSalesMetric::ConversionRate, SageSalesBasis{}, sampleSales(),
                                   SageSalesPeriodRange());

    QCOMPARE(summary.total(), 60.0 / 2500.0 * 100.0);
    QCOMPARE(summary.rankedEntries().at(0).m_mall, SageMall::Naver);
    QCOMPARE(summary.rankedEntries().at(0).m_value, 2.5);
}

void SageSalesSummaryTest::differenceFromTotalUsesPointsForConversion()
{
    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, sampleSales(),
                                             SageSalesPeriodRange());
    const SageSalesSummary averageSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{}, sampleSales(),
                                          SageSalesPeriodRange());

    QCOMPARE(conversionSummary.rankedEntries().at(0).m_differenceFromTotal, 2.5 - 2.4);
    QCOMPARE(averageSummary.rankedEntries().at(0).m_differenceFromTotal, (60000.0 / (4500000.0 / 110.0) - 1.0) * 100.0);
}

void SageSalesSummaryTest::changeComparesWithPreviousPeriod()
{
    const SageSalesSummary revenueSummary(SageSalesMetric::Revenue, SageSalesBasis{}, sampleSales(),
                                          SageSalesPeriodRange());
    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, sampleSales(),
                                             SageSalesPeriodRange());

    QCOMPARE(revenueSummary.rankedEntries().at(0).m_change, (2500000.0 / 2000000.0 - 1.0) * 100.0);
    QCOMPARE(revenueSummary.totalChange(), (4500000.0 / 3900000.0 - 1.0) * 100.0);
    QCOMPARE(conversionSummary.rankedEntries().at(0).m_change, 2.5 - 4.0);
}

void SageSalesSummaryTest::changeIsZeroWithoutPreviousValue()
{
    QCOMPARE(SageSalesSummary::calculateChange(SageSalesMetric::Revenue, 100.0, 0.0), 0.0);
}

void SageSalesSummaryTest::emptyInputHasNoData()
{
    const SageSalesSummary summary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange());

    QCOMPARE(summary.hasData(), false);
    QCOMPARE(summary.total(), 0.0);
    QCOMPARE(summary.excludedMalls(),
             QList<SageMall>({SageMall::Naver, SageMall::Coupang, SageMall::Cafe24, SageMall::Kurly}));
}

void SageSalesSummaryTest::shareAndDifferenceAreZeroWhenTotalIsZero()
{
    const QList<SageMallSalesDto> salesList = {
        makeSales(SageMall::Naver, {makeBin(100.0, 0.0, 0.0)}, {makeBin(100.0, 0.0, 0.0)}),
        makeSales(SageMall::Coupang, {makeBin(50.0, 0.0, 0.0)}, {makeBin(50.0, 0.0, 0.0)}),
    };
    const QList<SageSalesMetric> metrics = {SageSalesMetric::Revenue, SageSalesMetric::AverageOrderValue,
                                            SageSalesMetric::ConversionRate};

    for (const SageSalesMetric metric : metrics) {
        const SageSalesSummary summary(metric, SageSalesBasis{}, salesList, SageSalesPeriodRange());
        QCOMPARE(summary.total(), 0.0);
        QCOMPARE(summary.rankedEntries().size(), 2);
        for (const SageSalesSummaryEntry& entry : summary.rankedEntries()) {
            QCOMPARE(entry.m_sharePercent, 0.0);
            QCOMPARE(entry.m_differenceFromTotal, 0.0);
        }
    }
}

void SageSalesSummaryTest::orderMetricsAreZeroWhenAllOrdersAreRefundedAndDeducted()
{
    const SageSalesBinDto bin = makeRefundBin(500.0, 20.0, 20.0, 400000.0, 400000.0, 30000.0);
    const QList<SageMallSalesDto> salesList = {makeSales(SageMall::Naver, {bin}, {bin})};

    const SageSalesSummary deductedAverage(SageSalesMetric::AverageOrderValue, makeBasis(true, false), salesList,
                                           SageSalesPeriodRange());
    QCOMPARE(deductedAverage.total(), SAGE_SALES_EMPTY_VALUE);
    QCOMPARE(deductedAverage.rankedEntries().at(0).m_value, SAGE_SALES_EMPTY_VALUE);
    QCOMPARE(deductedAverage.rankedEntries().at(0).m_series, QList<double>({SAGE_SALES_EMPTY_VALUE}));

    const SageSalesSummary deductedConversion(SageSalesMetric::ConversionRate, makeBasis(true, false), salesList,
                                              SageSalesPeriodRange());
    QCOMPARE(deductedConversion.total(), 0.0);
    QCOMPARE(deductedConversion.rankedEntries().at(0).m_value, 0.0);
    QCOMPARE(deductedConversion.rankedEntries().at(0).m_series, QList<double>({0.0}));

    const SageSalesSummary keptAverage(SageSalesMetric::AverageOrderValue, makeBasis(false, false), salesList,
                                       SageSalesPeriodRange());
    QCOMPARE(keptAverage.total(), 400000.0 / 20.0);
    QCOMPARE(keptAverage.rankedEntries().at(0).m_value, 400000.0 / 20.0);

    const SageSalesSummary keptConversion(SageSalesMetric::ConversionRate, makeBasis(false, false), salesList,
                                          SageSalesPeriodRange());
    QCOMPARE(keptConversion.total(), 20.0 / 500.0 * 100.0);
    QCOMPARE(keptConversion.rankedEntries().at(0).m_value, 20.0 / 500.0 * 100.0);
}

void SageSalesSummaryTest::equalValuesKeepMallOrder()
{
    const QList<SageMallSalesDto> salesList = {
        makeSales(SageMall::Kurly, {makeBin(10.0, 1.0, 100.0)}, {}),
        makeSales(SageMall::Coupang, {makeBin(10.0, 1.0, 100.0)}, {}),
    };

    const SageSalesSummary summary(SageSalesMetric::Revenue, SageSalesBasis{}, salesList, SageSalesPeriodRange());

    QCOMPARE(summary.rankedEntries().at(0).m_mall, SageMall::Coupang);
    QCOMPARE(summary.rankedEntries().at(1).m_mall, SageMall::Kurly);
}

void SageSalesSummaryTest::seriesHoldsMetricOfEachBin()
{
    const SageSalesSummary revenueSummary(SageSalesMetric::Revenue, SageSalesBasis{}, sampleSales(),
                                          SageSalesPeriodRange());
    QCOMPARE(revenueSummary.rankedEntries().at(0).m_mall, SageMall::Naver);
    QCOMPARE(revenueSummary.rankedEntries().at(0).m_series, QList<double>({1500000.0, 1000000.0}));
    QCOMPARE(revenueSummary.rankedEntries().at(1).m_mall, SageMall::Kurly);
    QCOMPARE(revenueSummary.rankedEntries().at(1).m_series, QList<double>({1400000.0}));

    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, sampleSales(),
                                             SageSalesPeriodRange());
    QCOMPARE(conversionSummary.rankedEntries().at(0).m_mall, SageMall::Naver);
    QCOMPARE(conversionSummary.rankedEntries().at(0).m_series,
             QList<double>({30.0 / 1000.0 * 100.0, 20.0 / 1000.0 * 100.0}));
    QCOMPARE(SageSalesSummary::calculateSeries(SageSalesMetric::AverageOrderValue, SageSalesBasis{},
                                               {makeBin(10.0, 4.0, 1000.0)}),
             QList<double>({250.0}));
}

void SageSalesSummaryTest::totalSeriesCombinesIncludedMallsPerBin()
{
    const SageSalesSummary revenueSummary(SageSalesMetric::Revenue, SageSalesBasis{}, sampleSales(),
                                          SageSalesPeriodRange());
    QCOMPARE(revenueSummary.totalSeries(), QList<double>({3500000.0, 1000000.0}));

    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, sampleSales(),
                                             SageSalesPeriodRange());
    QCOMPARE(conversionSummary.totalSeries(), QList<double>({40.0 / 1500.0 * 100.0, 20.0 / 1000.0 * 100.0}));

    const SageSalesSummary emptySummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange());
    QCOMPARE(emptySummary.totalSeries(), QList<double>());
}

void SageSalesSummaryTest::metricFollowsBasis_data()
{
    QTest::addColumn<bool>("isRefundDeducted");
    QTest::addColumn<bool>("isShippingFeeIncluded");
    QTest::addColumn<int>("metric");
    QTest::addColumn<double>("expectedTotal");
    QTest::addColumn<double>("expectedPreviousTotal");
    QTest::addColumn<double>("expectedChange");

    const int revenue = static_cast<int>(SageSalesMetric::Revenue);
    const int visitors = static_cast<int>(SageSalesMetric::Visitors);
    const int averageOrderValue = static_cast<int>(SageSalesMetric::AverageOrderValue);
    const int conversionRate = static_cast<int>(SageSalesMetric::ConversionRate);

    QTest::newRow("revenue-deducted-shippingExcluded")
        << true << false << revenue << 750000.0 << 700000.0 << (750000.0 / 700000.0 - 1.0) * 100.0;
    QTest::newRow("revenue-deducted-shippingIncluded")
        << true << true << revenue << 850000.0 << 760000.0 << (850000.0 / 760000.0 - 1.0) * 100.0;
    QTest::newRow("revenue-kept-shippingExcluded")
        << false << false << revenue << 1000000.0 << 960000.0 << (1000000.0 / 960000.0 - 1.0) * 100.0;
    QTest::newRow("revenue-kept-shippingIncluded")
        << false << true << revenue << 1100000.0 << 1020000.0 << (1100000.0 / 1020000.0 - 1.0) * 100.0;

    QTest::newRow("visitors-deducted-shippingExcluded") << true << false << visitors << 1000.0 << 800.0 << 25.0;
    QTest::newRow("visitors-deducted-shippingIncluded") << true << true << visitors << 1000.0 << 800.0 << 25.0;
    QTest::newRow("visitors-kept-shippingExcluded") << false << false << visitors << 1000.0 << 800.0 << 25.0;
    QTest::newRow("visitors-kept-shippingIncluded") << false << true << visitors << 1000.0 << 800.0 << 25.0;

    QTest::newRow("averageOrderValue-deducted-shippingExcluded")
        << true << false << averageOrderValue << 750000.0 / 40.0 << 700000.0 / 28.0
        << ((750000.0 / 40.0) / (700000.0 / 28.0) - 1.0) * 100.0;
    QTest::newRow("averageOrderValue-deducted-shippingIncluded")
        << true << true << averageOrderValue << 750000.0 / 40.0 << 700000.0 / 28.0
        << ((750000.0 / 40.0) / (700000.0 / 28.0) - 1.0) * 100.0;
    QTest::newRow("averageOrderValue-kept-shippingExcluded")
        << false << false << averageOrderValue << 1000000.0 / 50.0 << 960000.0 / 32.0
        << ((1000000.0 / 50.0) / (960000.0 / 32.0) - 1.0) * 100.0;
    QTest::newRow("averageOrderValue-kept-shippingIncluded")
        << false << true << averageOrderValue << 1000000.0 / 50.0 << 960000.0 / 32.0
        << ((1000000.0 / 50.0) / (960000.0 / 32.0) - 1.0) * 100.0;

    QTest::newRow("conversionRate-deducted-shippingExcluded")
        << true << false << conversionRate << 40.0 / 1000.0 * 100.0 << 28.0 / 800.0 * 100.0
        << 40.0 / 1000.0 * 100.0 - 28.0 / 800.0 * 100.0;
    QTest::newRow("conversionRate-deducted-shippingIncluded")
        << true << true << conversionRate << 40.0 / 1000.0 * 100.0 << 28.0 / 800.0 * 100.0
        << 40.0 / 1000.0 * 100.0 - 28.0 / 800.0 * 100.0;
    QTest::newRow("conversionRate-kept-shippingExcluded")
        << false << false << conversionRate << 50.0 / 1000.0 * 100.0 << 32.0 / 800.0 * 100.0
        << 50.0 / 1000.0 * 100.0 - 32.0 / 800.0 * 100.0;
    QTest::newRow("conversionRate-kept-shippingIncluded")
        << false << true << conversionRate << 50.0 / 1000.0 * 100.0 << 32.0 / 800.0 * 100.0
        << 50.0 / 1000.0 * 100.0 - 32.0 / 800.0 * 100.0;
}

void SageSalesSummaryTest::metricFollowsBasis()
{
    QFETCH(bool, isRefundDeducted);
    QFETCH(bool, isShippingFeeIncluded);
    QFETCH(int, metric);
    QFETCH(double, expectedTotal);
    QFETCH(double, expectedPreviousTotal);
    QFETCH(double, expectedChange);

    const SageSalesSummary summary(static_cast<SageSalesMetric>(metric),
                                   makeBasis(isRefundDeducted, isShippingFeeIncluded), refundSales(),
                                   SageSalesPeriodRange());

    QCOMPARE(summary.total(), expectedTotal);
    QCOMPARE(summary.previousTotal(), expectedPreviousTotal);
    QCOMPARE(summary.totalChange(), expectedChange);
    QCOMPARE(summary.rankedEntries().at(0).m_value, expectedTotal);
    QCOMPARE(summary.rankedEntries().at(0).m_previousValue, expectedPreviousTotal);
    QCOMPARE(summary.rankedEntries().at(0).m_change, expectedChange);
}

void SageSalesSummaryTest::seriesFollowsBasis()
{
    const SageSalesSummary revenueSummary(SageSalesMetric::Revenue, makeBasis(false, true), refundSales(),
                                          SageSalesPeriodRange());
    QCOMPARE(revenueSummary.rankedEntries().at(0).m_series, QList<double>({660000.0, 440000.0}));
    QCOMPARE(revenueSummary.totalSeries(), QList<double>({660000.0, 440000.0}));

    const SageSalesBinDto bin = makeRefundBin(600.0, 30.0, 6.0, 600000.0, 150000.0, 60000.0);
    QCOMPARE(SageSalesSummary::calculateSeries(SageSalesMetric::AverageOrderValue, makeBasis(true, true), {bin}),
             QList<double>({450000.0 / 24.0}));
    QCOMPARE(SageSalesSummary::calculateSeries(SageSalesMetric::ConversionRate, makeBasis(true, false), {bin}),
             QList<double>({24.0 / 600.0 * 100.0}));
}

void SageSalesSummaryTest::basisApplicationFollowsMetric_data()
{
    QTest::addColumn<int>("metric");
    QTest::addColumn<bool>("isRefundDeductible");
    QTest::addColumn<bool>("isShippingFeeIncludable");

    QTest::newRow("revenue") << static_cast<int>(SageSalesMetric::Revenue) << true << true;
    QTest::newRow("averageOrderValue") << static_cast<int>(SageSalesMetric::AverageOrderValue) << true << false;
    QTest::newRow("conversionRate") << static_cast<int>(SageSalesMetric::ConversionRate) << true << false;
    QTest::newRow("visitors") << static_cast<int>(SageSalesMetric::Visitors) << false << false;
}

void SageSalesSummaryTest::basisApplicationFollowsMetric()
{
    QFETCH(int, metric);
    QFETCH(bool, isRefundDeductible);
    QFETCH(bool, isShippingFeeIncludable);

    QCOMPARE(SageSalesSummary::isRefundDeductibleMetric(static_cast<SageSalesMetric>(metric)), isRefundDeductible);
    QCOMPARE(SageSalesSummary::isShippingFeeIncludableMetric(static_cast<SageSalesMetric>(metric)),
             isShippingFeeIncludable);
}

void SageSalesSummaryTest::refundIsDeductedOnlyWhenBasisAndMetricAllow()
{
    SageSalesBasis refundIncluded;
    refundIncluded.m_isRefundDeducted = false;

    QVERIFY(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()).isRefundDeducted());
    QVERIFY(SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, {}, SageSalesPeriodRange())
                .isRefundDeducted());
    QVERIFY(
        !SageSalesSummary(SageSalesMetric::Visitors, SageSalesBasis{}, {}, SageSalesPeriodRange()).isRefundDeducted());
    QVERIFY(!SageSalesSummary(SageSalesMetric::Revenue, refundIncluded, {}, SageSalesPeriodRange()).isRefundDeducted());
}

void SageSalesSummaryTest::visitorsOnTodayCompareCompletedHoursOnly()
{
    const SageSalesSummary summary(SageSalesMetric::Visitors, SageSalesBasis{}, todaySales(14),
                                   todayRange(QTime(0, 0), QTime(14, 32)));

    QVERIFY(summary.isChangeComparable());
    QCOMPARE(summary.total(), 14 * 120.0);
    QCOMPARE(summary.previousTotal(), 14 * 100.0);
    QCOMPARE(summary.totalChange(), (14 * 120.0 / (14 * 100.0) - 1.0) * 100.0);
    const SageSalesSummaryEntry& entry = summary.rankedEntries().at(0);
    QCOMPARE(entry.m_value, summary.total());
    QCOMPARE(entry.m_previousValue, summary.previousTotal());
    QCOMPARE(entry.m_change, summary.totalChange());
    QCOMPARE(entry.m_sharePercent, 100.0);
    QCOMPARE(entry.m_series.size(), 15);
    QCOMPARE(entry.m_series.constLast(), 10.0);
    QCOMPARE(summary.totalSeries().size(), 15);
    QCOMPARE(summary.totalSeries().constLast(), 10.0);
}

void SageSalesSummaryTest::conversionOnTodayCutsOrdersWithVisitors()
{
    const SageSalesSummary summary(SageSalesMetric::ConversionRate, SageSalesBasis{}, todaySales(14),
                                   todayRange(QTime(0, 0), QTime(14, 32)));

    QCOMPARE(summary.total(), 14 * 3.0 / (14 * 120.0) * 100.0);
    QCOMPARE(summary.previousTotal(), 14 * 2.0 / (14 * 100.0) * 100.0);
    QCOMPARE(summary.totalChange(), 14 * 3.0 / (14 * 120.0) * 100.0 - 14 * 2.0 / (14 * 100.0) * 100.0);
    QCOMPARE(summary.rankedEntries().at(0).m_value, summary.total());
    QCOMPARE(summary.rankedEntries().at(0).m_series.constLast(), 1.0 / 10.0 * 100.0);
}

void SageSalesSummaryTest::revenueOnTodayKeepsMinuteComparison()
{
    const SageSalesPeriodRange range = todayRange(QTime(0, 0), QTime(14, 32));
    const SageSalesSummary revenueSummary(SageSalesMetric::Revenue, SageSalesBasis{}, todaySales(14), range);
    const SageSalesSummary averageSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{}, todaySales(14), range);

    QCOMPARE(revenueSummary.total(), 14 * 30000.0 + 5000.0);
    QCOMPARE(revenueSummary.previousTotal(), 14 * 20000.0 + 9000.0);
    QCOMPARE(averageSummary.total(), (14 * 30000.0 + 5000.0) / (14 * 3.0 + 1.0));
    QCOMPARE(averageSummary.previousTotal(), (14 * 20000.0 + 9000.0) / (14 * 2.0 + 1.0));
}

void SageSalesSummaryTest::visitorsOnTheHourKeepAllHours()
{
    const SageSalesSummary summary(SageSalesMetric::Visitors, SageSalesBasis{}, todaySales(14),
                                   todayRange(QTime(0, 0), QTime(14, 0)));

    QVERIFY(summary.isChangeComparable());
    QCOMPARE(summary.total(), 14 * 120.0 + 10.0);
    QCOMPARE(summary.previousTotal(), 14 * 100.0 + 60.0);
}

void SageSalesSummaryTest::visitorsInFirstHourKeepValueWithoutChange()
{
    const SageSalesPeriodRange range = todayRange(QTime(0, 0), QTime(0, 30));
    const SageSalesSummary visitorsSummary(SageSalesMetric::Visitors, SageSalesBasis{}, todaySales(0), range);
    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, todaySales(0), range);
    const SageSalesSummary revenueSummary(SageSalesMetric::Revenue, SageSalesBasis{}, todaySales(0), range);

    QVERIFY(!visitorsSummary.isChangeComparable());
    QCOMPARE(visitorsSummary.total(), 10.0);
    QCOMPARE(visitorsSummary.previousTotal(), 60.0);
    QCOMPARE(visitorsSummary.totalChange(), 0.0);
    QCOMPARE(visitorsSummary.rankedEntries().at(0).m_value, 10.0);
    QCOMPARE(visitorsSummary.rankedEntries().at(0).m_change, 0.0);
    QVERIFY(!conversionSummary.isChangeComparable());
    QCOMPARE(conversionSummary.total(), 1.0 / 10.0 * 100.0);
    QVERIFY(revenueSummary.isChangeComparable());
    QCOMPARE(revenueSummary.totalChange(), (5000.0 / 9000.0 - 1.0) * 100.0);

    const SageSalesSummary lastHourSummary(SageSalesMetric::Visitors, SageSalesBasis{}, todaySales(0),
                                           todayRange(QTime(23, 0), QTime(23, 30)));
    QVERIFY(!lastHourSummary.isChangeComparable());
    QCOMPARE(lastHourSummary.total(), 10.0);
    QCOMPARE(lastHourSummary.totalChange(), 0.0);
}

void SageSalesSummaryTest::visitorsOnSelectedHoursKeepAllHours()
{
    const SageSalesSummary summary(SageSalesMetric::Visitors, SageSalesBasis{}, todaySales(3),
                                   SageSalesPeriodRange::fromTodayHours(QDate(2026, 10, 7), QTime(9, 0), QTime(13, 0)));

    QVERIFY(summary.isChangeComparable());
    QCOMPARE(summary.total(), 3 * 120.0 + 10.0);
    QCOMPARE(summary.previousTotal(), 3 * 100.0 + 60.0);
}

void SageSalesSummaryTest::visitorsCountCompletedHoursFromStartHour()
{
    const SageSalesSummary summary(SageSalesMetric::Visitors, SageSalesBasis{}, todaySales(5),
                                   todayRange(QTime(9, 0), QTime(14, 32)));

    QCOMPARE(summary.total(), 5 * 120.0);
    QCOMPARE(summary.previousTotal(), 5 * 100.0);
    QCOMPARE(summary.rankedEntries().at(0).m_series.size(), 6);
}

void SageSalesSummaryTest::visitorsKeptDuringRefreshDropReceivedInProgressHour()
{
    const SageSalesSummary summary(SageSalesMetric::Visitors, SageSalesBasis{}, todaySales(14),
                                   todayRange(QTime(0, 0), QTime(15, 10)));

    QCOMPARE(summary.total(), 14 * 120.0);
    QCOMPARE(summary.previousTotal(), 14 * 100.0);
    QCOMPARE(summary.rankedEntries().at(0).m_series.size(), 15);
}

QTEST_GUILESS_MAIN(SageSalesSummaryTest)

#include "SageSalesSummaryTest.moc"
