#include "core/dashboard/SageSalesFormatter.h"

#include "core/dashboard/SageDashboardDefine.h"

#include <QObject>
#include <QString>
#include <QTest>

class SageSalesFormatterTest : public QObject
{
    Q_OBJECT

private slots:
    void formatValueWritesAllDigitsWithCommas_data();
    void formatValueWritesAllDigitsWithCommas();
    void formatValueRoundsConversionLikeToFixed_data();
    void formatValueRoundsConversionLikeToFixed();
    void formatSharePercentRoundsLikeToFixed_data();
    void formatSharePercentRoundsLikeToFixed();
    void formatDeltaMatchesDesign_data();
    void formatDeltaMatchesDesign();
    void deltaDirectionFollowsFlatLimit();
    void formatDifferenceMatchesDesign_data();
    void formatDifferenceMatchesDesign();
    void niceAxisStepMatchesDesign_data();
    void niceAxisStepMatchesDesign();
    void formatAxisTickWritesExactValue_data();
    void formatAxisTickWritesExactValue();
    void labelsMatchDesign();
};

void SageSalesFormatterTest::formatValueWritesAllDigitsWithCommas_data()
{
    QTest::addColumn<int>("metric");
    QTest::addColumn<double>("value");
    QTest::addColumn<QString>("expected");

    const int revenue = static_cast<int>(SageSalesMetric::Revenue);
    const int visitors = static_cast<int>(SageSalesMetric::Visitors);
    const int averageOrderValue = static_cast<int>(SageSalesMetric::AverageOrderValue);
    QTest::newRow("revenue-eok") << revenue << 578210000.0 << QStringLiteral("578,210,000");
    QTest::newRow("revenue-below-eok") << revenue << 99995000.0 << QStringLiteral("99,995,000");
    QTest::newRow("visitors") << visitors << 426118.0 << QStringLiteral("426,118");
    QTest::newRow("aov-half-up") << averageOrderValue << 46812.5 << QStringLiteral("46,813");
    QTest::newRow("aov-below-half") << averageOrderValue << 46812.4999 << QStringLiteral("46,812");
    QTest::newRow("half-up-carry") << revenue << 999.5 << QStringLiteral("1,000");
    QTest::newRow("just-below-half") << revenue << 0.49999999999999994 << QStringLiteral("0");
    QTest::newRow("two-and-half") << revenue << 2.5 << QStringLiteral("3");
    QTest::newRow("large-half") << revenue << 1000000000000000.5 << QStringLiteral("1,000,000,000,000,001");
    QTest::newRow("design-d30-naver") << revenue << 626226401.6984292 << QStringLiteral("626,226,402");
}

void SageSalesFormatterTest::formatValueWritesAllDigitsWithCommas()
{
    QFETCH(int, metric);
    QFETCH(double, value);
    QFETCH(QString, expected);

    QCOMPARE(SageSalesFormatter::formatValue(static_cast<SageSalesMetric>(metric), value), expected);
}

void SageSalesFormatterTest::formatValueRoundsConversionLikeToFixed_data()
{
    QTest::addColumn<double>("value");
    QTest::addColumn<QString>("expected");

    QTest::newRow("design") << 2.84 << QStringLiteral("2.84%");
    QTest::newRow("binary-below-half") << 2.675 << QStringLiteral("2.67%");
    QTest::newRow("exact-half") << 0.125 << QStringLiteral("0.13%");
    QTest::newRow("binary-below-half-small") << 1.005 << QStringLiteral("1.00%");
    QTest::newRow("binary-above-half") << 2.845 << QStringLiteral("2.85%");
    QTest::newRow("binary-above-half-2") << 8.345 << QStringLiteral("8.35%");
    QTest::newRow("design-d30-coupang") << 4.0910665511607975 << QStringLiteral("4.09%");
}

void SageSalesFormatterTest::formatValueRoundsConversionLikeToFixed()
{
    QFETCH(double, value);
    QFETCH(QString, expected);

    QCOMPARE(SageSalesFormatter::formatValue(SageSalesMetric::ConversionRate, value), expected);
}

void SageSalesFormatterTest::formatSharePercentRoundsLikeToFixed_data()
{
    QTest::addColumn<double>("sharePercent");
    QTest::addColumn<QString>("expected");

    QTest::newRow("exact-half") << 1.25 << QStringLiteral("1.3%");
    QTest::newRow("binary-above-half") << 1.35 << QStringLiteral("1.4%");
    QTest::newRow("binary-below-half") << 1.45 << QStringLiteral("1.4%");
    QTest::newRow("small") << 0.05 << QStringLiteral("0.1%");
    QTest::newRow("quarter") << 0.25 << QStringLiteral("0.3%");
    QTest::newRow("whole") << 100.0 << QStringLiteral("100.0%");
}

void SageSalesFormatterTest::formatSharePercentRoundsLikeToFixed()
{
    QFETCH(double, sharePercent);
    QFETCH(QString, expected);

    QCOMPARE(SageSalesFormatter::formatSharePercent(sharePercent), expected);
}

void SageSalesFormatterTest::formatDeltaMatchesDesign_data()
{
    QTest::addColumn<int>("metric");
    QTest::addColumn<double>("change");
    QTest::addColumn<QString>("expected");

    const int revenue = static_cast<int>(SageSalesMetric::Revenue);
    const int conversion = static_cast<int>(SageSalesMetric::ConversionRate);
    QTest::newRow("up") << revenue << 7.65 << QStringLiteral("▲ 7.7%");
    QTest::newRow("up-binary-below-half") << revenue << 13.45 << QStringLiteral("▲ 13.4%");
    QTest::newRow("down") << revenue << -10.55 << QStringLiteral("▼ 10.6%");
    QTest::newRow("limit-up") << revenue << 0.05 << QStringLiteral("▲ 0.1%");
    QTest::newRow("limit-down") << revenue << -0.05 << QStringLiteral("▼ 0.1%");
    QTest::newRow("flat-up") << revenue << 0.0499 << QStringLiteral("– 0.0%");
    QTest::newRow("flat-down") << revenue << -0.04 << QStringLiteral("– 0.0%");
    QTest::newRow("flat-zero") << revenue << 0.0 << QStringLiteral("– 0.0%");
    QTest::newRow("point-up") << conversion << 0.27 << QStringLiteral("▲ 0.27%p");
    QTest::newRow("point-limit") << conversion << 0.005 << QStringLiteral("▲ 0.01%p");
    QTest::newRow("point-flat") << conversion << 0.0049 << QStringLiteral("– 0.00%p");
    QTest::newRow("point-down-binary") << conversion << -0.015 << QStringLiteral("▼ 0.01%p");
    QTest::newRow("point-down") << conversion << -0.0051 << QStringLiteral("▼ 0.01%p");
}

void SageSalesFormatterTest::formatDeltaMatchesDesign()
{
    QFETCH(int, metric);
    QFETCH(double, change);
    QFETCH(QString, expected);

    QCOMPARE(SageSalesFormatter::formatDelta(static_cast<SageSalesMetric>(metric), change), expected);
}

void SageSalesFormatterTest::deltaDirectionFollowsFlatLimit()
{
    QCOMPARE(SageSalesFormatter::deltaDirection(SageSalesMetric::Revenue, 0.05), SageSalesDeltaDirection::Up);
    QCOMPARE(SageSalesFormatter::deltaDirection(SageSalesMetric::Revenue, -0.05), SageSalesDeltaDirection::Down);
    QCOMPARE(SageSalesFormatter::deltaDirection(SageSalesMetric::Revenue, 0.0499), SageSalesDeltaDirection::Flat);
    QCOMPARE(SageSalesFormatter::deltaDirection(SageSalesMetric::ConversionRate, 0.0049),
             SageSalesDeltaDirection::Flat);
    QCOMPARE(SageSalesFormatter::deltaDirection(SageSalesMetric::ConversionRate, -0.005),
             SageSalesDeltaDirection::Down);
}

void SageSalesFormatterTest::formatDifferenceMatchesDesign_data()
{
    QTest::addColumn<int>("metric");
    QTest::addColumn<double>("difference");
    QTest::addColumn<QString>("expected");

    const int averageOrderValue = static_cast<int>(SageSalesMetric::AverageOrderValue);
    const int conversion = static_cast<int>(SageSalesMetric::ConversionRate);
    QTest::newRow("above") << averageOrderValue << 48.3 << QStringLiteral("+48.3%");
    QTest::newRow("below") << averageOrderValue << -21.6 << QStringLiteral("−21.6%");
    QTest::newRow("zero") << averageOrderValue << 0.0 << QStringLiteral("+0.0%");
    QTest::newRow("binary-below-half") << averageOrderValue << 13.45 << QStringLiteral("+13.4%");
    QTest::newRow("point-above") << conversion << 0.91 << QStringLiteral("+0.91%p");
    QTest::newRow("point-below") << conversion << -0.32 << QStringLiteral("−0.32%p");
    QTest::newRow("point-exact-half") << conversion << -0.125 << QStringLiteral("−0.13%p");
}

void SageSalesFormatterTest::formatDifferenceMatchesDesign()
{
    QFETCH(int, metric);
    QFETCH(double, difference);
    QFETCH(QString, expected);

    QCOMPARE(SageSalesFormatter::formatDifference(static_cast<SageSalesMetric>(metric), difference), expected);
}

void SageSalesFormatterTest::niceAxisStepMatchesDesign_data()
{
    QTest::addColumn<double>("rawStep");
    QTest::addColumn<double>("expectedStep");
    QTest::addColumn<int>("expectedDecimals");

    QTest::newRow("five-small") << 0.3 << 0.5 << 1;
    QTest::newRow("five-large") << 32000000.0 << 50000000.0 << 0;
    QTest::newRow("two-half") << 21000000.0 << 25000000.0 << 0;
    QTest::newRow("two") << 0.13 << 0.2 << 1;
    QTest::newRow("two-half-small") << 0.21 << 0.25 << 2;
    QTest::newRow("two-half-unit") << 2.1 << 2.5 << 1;
    QTest::newRow("two-half-tens") << 21.0 << 25.0 << 0;
    QTest::newRow("two-half-man") << 21000.0 << 25000.0 << 0;
    QTest::newRow("one") << 1.0 << 1.0 << 0;
    QTest::newRow("zero") << 0.0 << 1.0 << 0;
    QTest::newRow("ten") << 9.5 << 10.0 << 0;
    QTest::newRow("ten-small") << 0.095 << 0.1 << 1;
    QTest::newRow("two-thousand") << 1234.0 << 2000.0 << 0;
    QTest::newRow("tiny") << 0.0003 << 0.0005 << 4;
}

void SageSalesFormatterTest::niceAxisStepMatchesDesign()
{
    QFETCH(double, rawStep);
    QFETCH(double, expectedStep);
    QFETCH(int, expectedDecimals);

    const SageSalesAxisStep step = SageSalesFormatter::niceAxisStep(rawStep);

    QCOMPARE(step.m_value, expectedStep);
    QCOMPARE(step.m_decimals, expectedDecimals);
}

void SageSalesFormatterTest::formatAxisTickWritesExactValue_data()
{
    QTest::addColumn<int>("metric");
    QTest::addColumn<double>("tickValue");
    QTest::addColumn<int>("stepDecimals");
    QTest::addColumn<QString>("expected");

    const int revenue = static_cast<int>(SageSalesMetric::Revenue);
    const int visitors = static_cast<int>(SageSalesMetric::Visitors);
    const int averageOrderValue = static_cast<int>(SageSalesMetric::AverageOrderValue);
    const int conversion = static_cast<int>(SageSalesMetric::ConversionRate);
    QTest::newRow("zero") << revenue << 0.0 << 0 << QStringLiteral("0");
    QTest::newRow("eok") << revenue << 200000000.0 << 0 << QStringLiteral("2억");
    QTest::newRow("eok-half") << revenue << 150000000.0 << 0 << QStringLiteral("1.5억");
    QTest::newRow("eok-quarter-not-rounded") << revenue << 125000000.0 << 0 << QStringLiteral("1.25억");
    QTest::newRow("man") << revenue << 500000.0 << 0 << QStringLiteral("50만");
    QTest::newRow("man-many") << revenue << 75000000.0 << 0 << QStringLiteral("7500만");
    QTest::newRow("man-two-half-step") << revenue << 25000.0 << 0 << QStringLiteral("2.5만");
    QTest::newRow("man-two-half-step-third") << revenue << 75000.0 << 0 << QStringLiteral("7.5만");
    QTest::newRow("eok-two-half-step") << revenue << 225000000.0 << 0 << QStringLiteral("2.25억");
    QTest::newRow("aov-man") << averageOrderValue << 20000.0 << 0 << QStringLiteral("2만");
    QTest::newRow("aov-man-fraction") << averageOrderValue << 12500.0 << 0 << QStringLiteral("1.25만");
    QTest::newRow("small-won") << averageOrderValue << 2500.0 << 0 << QStringLiteral("2,500");
    QTest::newRow("visitors") << visitors << 25000.0 << 0 << QStringLiteral("25,000");
    QTest::newRow("percent-zero") << conversion << 0.0 << 1 << QStringLiteral("0");
    QTest::newRow("percent-whole") << conversion << 2.0 << 0 << QStringLiteral("2.0%");
    QTest::newRow("percent-whole-half-step") << conversion << 2.0 << 1 << QStringLiteral("2.0%");
    QTest::newRow("percent-whole-quarter-step") << conversion << 2.0 << 2 << QStringLiteral("2.0%");
    QTest::newRow("percent-half") << conversion << 1.5 << 1 << QStringLiteral("1.5%");
    QTest::newRow("percent-half-quarter-step") << conversion << 1.5 << 2 << QStringLiteral("1.5%");
    QTest::newRow("percent-quarter") << conversion << 0.75 << 2 << QStringLiteral("0.75%");
    QTest::newRow("percent-quarter-not-rounded") << conversion << 1.25 << 2 << QStringLiteral("1.25%");
    QTest::newRow("percent-binary-sum") << conversion << 0.6000000000000001 << 1 << QStringLiteral("0.6%");
    QTest::newRow("percent-binary-sum-whole") << conversion << 3.0000000000000004 << 1 << QStringLiteral("3.0%");
}

void SageSalesFormatterTest::formatAxisTickWritesExactValue()
{
    QFETCH(int, metric);
    QFETCH(double, tickValue);
    QFETCH(int, stepDecimals);
    QFETCH(QString, expected);

    QCOMPARE(SageSalesFormatter::formatAxisTick(static_cast<SageSalesMetric>(metric), tickValue, stepDecimals),
             expected);
}

void SageSalesFormatterTest::labelsMatchDesign()
{
    QCOMPARE(SageSalesFormatter::mallName(SageMall::Naver), QStringLiteral("네이버 스마트스토어"));
    QCOMPARE(SageSalesFormatter::mallShortName(SageMall::Cafe24), QStringLiteral("CAFE24"));
    QCOMPARE(SageSalesFormatter::metricLabel(SageSalesMetric::AverageOrderValue), QStringLiteral("상품결제단가"));
    QCOMPARE(SageSalesFormatter::unitLabel(SageSalesFormatter::metricUnit(SageSalesMetric::Visitors)),
             QStringLiteral("명"));
    QCOMPARE(SageSalesFormatter::periodLabel(SageSalesPeriod::RecentWeek), QStringLiteral("최근 7일"));
    QCOMPARE(SageSalesFormatter::periodLabel(SageSalesPeriod::RecentMonth), QStringLiteral("최근 30일"));
    QCOMPARE(SageSalesFormatter::periodLabel(SageSalesPeriod::Custom), QStringLiteral("직접 지정"));
}

QTEST_GUILESS_MAIN(SageSalesFormatterTest)

#include "SageSalesFormatterTest.moc"
