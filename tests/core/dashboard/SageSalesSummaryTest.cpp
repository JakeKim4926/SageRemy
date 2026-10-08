#include "core/dashboard/SageSalesSummary.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesBinDto.h"

#include <QList>
#include <QObject>
#include <QTest>

namespace {

SageSalesBinDto makeBin(double visitors, double orders, double revenue)
{
    SageSalesBinDto bin;
    bin.m_visitors = visitors;
    bin.m_orders = orders;
    bin.m_revenue = revenue;
    return bin;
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

}

class SageSalesSummaryTest : public QObject
{
    Q_OBJECT

private slots:
    void revenueTotalAddsMallsWithData();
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
    void equalValuesKeepMallOrder();
    void seriesHoldsMetricOfEachBin();
    void totalSeriesCombinesIncludedMallsPerBin();
};

void SageSalesSummaryTest::revenueTotalAddsMallsWithData()
{
    const SageSalesSummary summary(SageSalesMetric::Revenue, sampleSales());

    QCOMPARE(summary.hasData(), true);
    QCOMPARE(summary.total(), 4500000.0);
    QCOMPARE(summary.previousTotal(), 3900000.0);
}

void SageSalesSummaryTest::entriesAreRankedByValueDescending()
{
    const SageSalesSummary summary(SageSalesMetric::Revenue, sampleSales());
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
    const SageSalesSummary summary(SageSalesMetric::Revenue, sampleSales());

    QCOMPARE(summary.rankedEntries().at(0).m_sharePercent, 2500000.0 / 4500000.0 * 100.0);
}

void SageSalesSummaryTest::excludedMallsKeepMallOrder()
{
    const SageSalesSummary summary(SageSalesMetric::Revenue, sampleSales());

    QCOMPARE(summary.excludedMalls(), QList<SageMall>({SageMall::Coupang}));
}

void SageSalesSummaryTest::visitorsMetricsExcludeMallWithoutVisitors()
{
    const SageSalesSummary visitorsSummary(SageSalesMetric::Visitors, sampleSales());
    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, sampleSales());

    QCOMPARE(visitorsSummary.total(), 2500.0);
    QCOMPARE(visitorsSummary.excludedMalls(), QList<SageMall>({SageMall::Coupang, SageMall::Kurly}));
    QCOMPARE(conversionSummary.rankedEntries().size(), 2);
    QCOMPARE(conversionSummary.excludedMalls(), QList<SageMall>({SageMall::Coupang, SageMall::Kurly}));
}

void SageSalesSummaryTest::averageOrderValueDividesRevenueByOrders()
{
    const SageSalesSummary summary(SageSalesMetric::AverageOrderValue, sampleSales());

    QCOMPARE(summary.total(), 4500000.0 / 110.0);
    QCOMPARE(summary.rankedEntries().at(0).m_mall, SageMall::Cafe24);
    QCOMPARE(summary.rankedEntries().at(0).m_value, 60000.0);
    QCOMPARE(summary.excludedMalls(), QList<SageMall>({SageMall::Coupang}));
}

void SageSalesSummaryTest::conversionRateDividesOrdersByVisitors()
{
    const SageSalesSummary summary(SageSalesMetric::ConversionRate, sampleSales());

    QCOMPARE(summary.total(), 60.0 / 2500.0 * 100.0);
    QCOMPARE(summary.rankedEntries().at(0).m_mall, SageMall::Naver);
    QCOMPARE(summary.rankedEntries().at(0).m_value, 2.5);
}

void SageSalesSummaryTest::differenceFromTotalUsesPointsForConversion()
{
    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, sampleSales());
    const SageSalesSummary averageSummary(SageSalesMetric::AverageOrderValue, sampleSales());

    QCOMPARE(conversionSummary.rankedEntries().at(0).m_differenceFromTotal, 2.5 - 2.4);
    QCOMPARE(averageSummary.rankedEntries().at(0).m_differenceFromTotal, (60000.0 / (4500000.0 / 110.0) - 1.0) * 100.0);
}

void SageSalesSummaryTest::changeComparesWithPreviousPeriod()
{
    const SageSalesSummary revenueSummary(SageSalesMetric::Revenue, sampleSales());
    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, sampleSales());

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
    const SageSalesSummary summary(SageSalesMetric::Revenue, {});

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
        const SageSalesSummary summary(metric, salesList);
        QCOMPARE(summary.total(), 0.0);
        QCOMPARE(summary.rankedEntries().size(), 2);
        for (const SageSalesSummaryEntry& entry : summary.rankedEntries()) {
            QCOMPARE(entry.m_sharePercent, 0.0);
            QCOMPARE(entry.m_differenceFromTotal, 0.0);
        }
    }
}

void SageSalesSummaryTest::equalValuesKeepMallOrder()
{
    const QList<SageMallSalesDto> salesList = {
        makeSales(SageMall::Kurly, {makeBin(10.0, 1.0, 100.0)}, {}),
        makeSales(SageMall::Coupang, {makeBin(10.0, 1.0, 100.0)}, {}),
    };

    const SageSalesSummary summary(SageSalesMetric::Revenue, salesList);

    QCOMPARE(summary.rankedEntries().at(0).m_mall, SageMall::Coupang);
    QCOMPARE(summary.rankedEntries().at(1).m_mall, SageMall::Kurly);
}

void SageSalesSummaryTest::seriesHoldsMetricOfEachBin()
{
    const SageSalesSummary revenueSummary(SageSalesMetric::Revenue, sampleSales());
    QCOMPARE(revenueSummary.rankedEntries().at(0).m_mall, SageMall::Naver);
    QCOMPARE(revenueSummary.rankedEntries().at(0).m_series, QList<double>({1500000.0, 1000000.0}));
    QCOMPARE(revenueSummary.rankedEntries().at(1).m_mall, SageMall::Kurly);
    QCOMPARE(revenueSummary.rankedEntries().at(1).m_series, QList<double>({1400000.0}));

    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, sampleSales());
    QCOMPARE(conversionSummary.rankedEntries().at(0).m_mall, SageMall::Naver);
    QCOMPARE(conversionSummary.rankedEntries().at(0).m_series,
             QList<double>({30.0 / 1000.0 * 100.0, 20.0 / 1000.0 * 100.0}));
    QCOMPARE(SageSalesSummary::calculateSeries(SageSalesMetric::AverageOrderValue, {makeBin(10.0, 4.0, 1000.0)}),
             QList<double>({250.0}));
}

void SageSalesSummaryTest::totalSeriesCombinesIncludedMallsPerBin()
{
    const SageSalesSummary revenueSummary(SageSalesMetric::Revenue, sampleSales());
    QCOMPARE(revenueSummary.totalSeries(), QList<double>({3500000.0, 1000000.0}));

    const SageSalesSummary conversionSummary(SageSalesMetric::ConversionRate, sampleSales());
    QCOMPARE(conversionSummary.totalSeries(), QList<double>({40.0 / 1500.0 * 100.0, 20.0 / 1000.0 * 100.0}));

    const SageSalesSummary emptySummary(SageSalesMetric::Revenue, {});
    QCOMPARE(emptySummary.totalSeries(), QList<double>());
}

QTEST_GUILESS_MAIN(SageSalesSummaryTest)

#include "SageSalesSummaryTest.moc"
