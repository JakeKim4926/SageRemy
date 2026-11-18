#include "core/dashboard/SageSalesFormatter.h"

#include "SageTestTimeZone.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesBoard.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>
#include <QTimeZone>
#include <QtTypes>

#include <optional>

namespace {

SageMallSalesDto makeSales(SageMall mall)
{
    SageSalesBinDto bin;
    bin.m_visitors = 1000.0;
    bin.m_productOrders = 10.0;
    bin.m_paidProductAmount = 100000.0;
    SageMallSalesDto sales;
    sales.m_mall = mall;
    sales.m_currentBins = {bin};
    sales.m_previousBins = {bin};
    return sales;
}

QList<SageMallSalesStatusDto> makeStatuses(SageMallSalesState naver, SageMallSalesState coupang,
                                           SageMallSalesState cafe24, SageMallSalesState kurly)
{
    QList<SageMallSalesStatusDto> statuses;
    const QList<SageMallSalesState> states = {naver, coupang, cafe24, kurly};
    for (int mallIndex = 0; mallIndex < SAGE_MALLS.size(); ++mallIndex) {
        SageMallSalesStatusDto status;
        status.m_mall = SAGE_MALLS.at(mallIndex);
        status.m_state = states.at(mallIndex);
        statuses.append(status);
    }
    return statuses;
}

QString stateLabelOf(SageMallSalesState state, SageMallErrorKind errorKind = SageMallErrorKind::Connection)
{
    SageMallSalesStatusDto status;
    status.m_state = state;
    status.m_errorKind = errorKind;
    return SageSalesFormatter::mallStateLabel(status);
}

QStringList totalLabelFormsOf(SageSalesMetric metric, const QList<SageMall>& dataMalls,
                              const QList<SageMallSalesStatusDto>& statuses)
{
    QList<SageMallSalesDto> salesList;
    for (const SageMall mall : dataMalls) {
        salesList.append(makeSales(mall));
    }
    const SageMallSalesBoard board(SageSalesSummary(metric, SageSalesBasis{}, salesList, SageSalesPeriodRange()),
                                   statuses);
    return SageSalesFormatter::totalLabelForms(metric, board);
}

}

class SageSalesFormatterTest : public QObject
{
    Q_OBJECT

private slots:
    void formatValueWritesAllDigitsWithCommas_data();
    void formatValueWritesAllDigitsWithCommas();
    void formatValueRoundsConversionLikeToFixed_data();
    void formatValueRoundsConversionLikeToFixed();
    void formatNumberLeavesOutPercentSign();
    void formatValueWithUnitMatchesDesign();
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
    void mallStateLabelMatchesDesignBadges();
    void mallErrorLabelNamesErrorKind();
    void previousPeriodLabelFollowsBinUnit();
    void visitorLabelsNameCompletedHourOnToday_data();
    void visitorLabelsNameCompletedHourOnToday();
    void visitorLabelsKeepSelectedHoursAndDays();
    void summaryDeltaIsDashWithoutCompletedHour();
    void totalLabelNamesSumOrOverall();
    void joinedMallShortNamesKeepsOrder();
    void totalLabelFormsShortenInDesignOrder();
    void totalLabelFormsCountStatesInDesignOrder();
    void totalLabelFormsCountErrorKindsSeparately();
    void totalLabelFormsKeepHeadOnlyWithoutExclusion();
    void mallStateCauseMatchesDesign();
    void singleLineCauseJoinsLinesWithMiddleDot_data();
    void singleLineCauseJoinsLinesWithMiddleDot();
    void mallErrorCauseIsShortCauseOfErrorStateOnly();
    void joinedErrorTextJoinsWithOneSpaceAndSkipsEmptyText_data();
    void joinedErrorTextJoinsWithOneSpaceAndSkipsEmptyText();
    void emptyRangeCauseWritesRangeTime();
    void dayBinLabelsMatchDesign();
    void hourBinLabelsMatchDesign();
    void selectedHourBinLabelsStartAtStartHour();
    void periodFieldTextMatchesDesign();
    void periodFieldTextMarksOnlyEndAsCurrent();
    void periodFieldTextWritesSelectedHours();
    void customFieldTextLeavesEndOpenWithoutLastDate();
    void periodCaptionMatchesDesign();
    void periodCaptionKeepsOnTheHourRange();
    void periodCaptionWritesSelectedHours();
    void emptyRangeChartBodyWritesRangeTime();
    void customRangeHintWithStartOnlyShowsLimit();
    void customRangeHintWithBothDatesShowsDayCount();
    void hourLabelWritesTimeOnly();
    void currentTimeLabelMarksCurrentTime();
    void dateTimeLabelsMatchDesign();
    void dateTimeLabelsShowKstInAnyProcessTimeZone_data();
    void dateTimeLabelsShowKstInAnyProcessTimeZone();
    void errorReportTextListsEveryErrorMallInDesignOrder();
    void errorReportTextMarksMissingServerResponse();
    void formatByteSizeWritesBytesThenRoundedKilobytesThenMegabytes_data();
    void formatByteSizeWritesBytesThenRoundedKilobytesThenMegabytes();
    void serverResponseTextsMatchDesignForEachState_data();
    void serverResponseTextsMatchDesignForEachState();
    void errorReportTextWritesServerResponseStateNote();
    void calendarTitlesMatchDesign();
    void shippingFeeBasisNoteMatchesDesign();
    void salesBasisLabelMatchesDesign_data();
    void salesBasisLabelMatchesDesign();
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

void SageSalesFormatterTest::formatNumberLeavesOutPercentSign()
{
    QCOMPARE(SageSalesFormatter::formatNumber(SageSalesMetric::ConversionRate, 3.1789), QStringLiteral("3.18"));
    QCOMPARE(SageSalesFormatter::formatNumber(SageSalesMetric::ConversionRate, 2.675), QStringLiteral("2.67"));
    QCOMPARE(SageSalesFormatter::formatNumber(SageSalesMetric::Revenue, 1151745578.2122),
             QStringLiteral("1,151,745,578"));
    QCOMPARE(SageSalesFormatter::formatNumber(SageSalesMetric::Visitors, 853509.7), QStringLiteral("853,510"));
}

void SageSalesFormatterTest::formatValueWithUnitMatchesDesign()
{
    QCOMPARE(SageSalesFormatter::formatValueWithUnit(SageSalesMetric::Revenue, 626226401.69842923),
             QStringLiteral("626,226,402 원"));
    QCOMPARE(SageSalesFormatter::formatValueWithUnit(SageSalesMetric::Visitors, 467532.9946281212),
             QStringLiteral("467,533 명"));
    QCOMPARE(SageSalesFormatter::formatValueWithUnit(SageSalesMetric::ConversionRate, 4.0910665511607975),
             QStringLiteral("4.09%"));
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

void SageSalesFormatterTest::mallStateLabelMatchesDesignBadges()
{
    QCOMPARE(stateLabelOf(SageMallSalesState::Normal), QStringLiteral("정상"));
    QCOMPARE(stateLabelOf(SageMallSalesState::Loading), QStringLiteral("불러오는 중"));
    QCOMPARE(stateLabelOf(SageMallSalesState::Refreshing), QStringLiteral("불러오는 중"));
    QCOMPARE(stateLabelOf(SageMallSalesState::Error), QStringLiteral("연동 오류"));
    QCOMPARE(stateLabelOf(SageMallSalesState::Error, SageMallErrorKind::RocketGrowth),
             QStringLiteral("로켓그로스 오류"));
    QCOMPARE(stateLabelOf(SageMallSalesState::Unlinked), QStringLiteral("미연동"));
    QCOMPARE(stateLabelOf(SageMallSalesState::NotProvided), QStringLiteral("미제공"));
    QCOMPARE(stateLabelOf(SageMallSalesState::EmptyRange), QStringLiteral("범위 없음"));
}

void SageSalesFormatterTest::mallErrorLabelNamesErrorKind()
{
    QCOMPARE(SageSalesFormatter::mallErrorLabel(SageMallErrorKind::Connection), QStringLiteral("연동 오류"));
    QCOMPARE(SageSalesFormatter::mallErrorLabel(SageMallErrorKind::RocketGrowth), QStringLiteral("로켓그로스 오류"));
}

void SageSalesFormatterTest::previousPeriodLabelFollowsBinUnit()
{
    const QDate referenceDate(2026, 10, 7);
    QCOMPARE(SageSalesFormatter::previousPeriodLabel(SageSalesMetric::Revenue,
                                                     SageSalesPeriodRange::fromRecentDays(30, referenceDate)),
             QStringLiteral("이전 30일"));
    QCOMPARE(
        SageSalesFormatter::previousPeriodLabel(
            SageSalesMetric::Revenue, SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 23), QDate(2026, 10, 6))),
        QStringLiteral("이전 14일"));
    QCOMPARE(SageSalesFormatter::previousPeriodLabel(
                 SageSalesMetric::Revenue, SageSalesPeriodRange::fromToday(referenceDate, QTime(0, 0), QTime(14, 32))),
             QStringLiteral("어제 같은 시간"));
}

void SageSalesFormatterTest::visitorLabelsNameCompletedHourOnToday_data()
{
    QTest::addColumn<int>("metric");
    QTest::addColumn<QTime>("startTime");
    QTest::addColumn<QTime>("currentTime");
    QTest::addColumn<QString>("expectedCaption");
    QTest::addColumn<QString>("expectedSub");
    QTest::addColumn<QString>("expectedPreviousLabel");

    const int visitors = static_cast<int>(SageSalesMetric::Visitors);
    const int conversionRate = static_cast<int>(SageSalesMetric::ConversionRate);
    const int revenue = static_cast<int>(SageSalesMetric::Revenue);
    const int averageOrderValue = static_cast<int>(SageSalesMetric::AverageOrderValue);
    QTest::newRow("visitors-14:32") << visitors << QTime(0, 0) << QTime(14, 32)
                                    << QStringLiteral("방문자는 14:00까지 비교 · 1시간 단위")
                                    << QStringLiteral("14:00까지 · 어제 대비") << QStringLiteral("어제 ~14:00");
    QTest::newRow("conversionRate-14:32")
        << conversionRate << QTime(0, 0) << QTime(14, 32) << QStringLiteral("방문자는 14:00까지 비교 · 1시간 단위")
        << QStringLiteral("14:00까지 · 어제 대비") << QStringLiteral("어제 ~14:00");
    QTest::newRow("conversionRate-start-09-14:32")
        << conversionRate << QTime(9, 0) << QTime(14, 32) << QStringLiteral("방문자는 14:00까지 비교 · 1시간 단위")
        << QStringLiteral("14:00까지 · 어제 대비") << QStringLiteral("어제 ~14:00");
    QTest::newRow("revenue-14:32") << revenue << QTime(0, 0) << QTime(14, 32)
                                   << QStringLiteral("비교: 어제 00:00 ~ 14:32")
                                   << QStringLiteral("어제 같은 시간 대비") << QStringLiteral("어제 같은 시간");
    QTest::newRow("averageOrderValue-14:32")
        << averageOrderValue << QTime(0, 0) << QTime(14, 32) << QStringLiteral("비교: 어제 00:00 ~ 14:32")
        << QStringLiteral("어제 같은 시간 대비") << QStringLiteral("어제 같은 시간");
    QTest::newRow("visitors-on-the-hour")
        << visitors << QTime(0, 0) << QTime(14, 0) << QStringLiteral("비교: 어제 00:00 ~ 14:00")
        << QStringLiteral("어제 같은 시간 대비") << QStringLiteral("어제 같은 시간");
    QTest::newRow("visitors-00:30") << visitors << QTime(0, 0) << QTime(0, 30)
                                    << QStringLiteral("비교: 어제 00:00 ~ 00:30") << QStringLiteral("01:00부터 비교")
                                    << QStringLiteral("어제 같은 시간");
    QTest::newRow("visitors-start-09-09:30")
        << visitors << QTime(9, 0) << QTime(9, 30) << QStringLiteral("비교: 어제 09:00 ~ 09:30")
        << QStringLiteral("10:00부터 비교") << QStringLiteral("어제 같은 시간");
    QTest::newRow("visitors-start-23-23:30")
        << visitors << QTime(23, 0) << QTime(23, 30) << QStringLiteral("비교: 어제 23:00 ~ 23:30")
        << QStringLiteral("어제 같은 시간 대비") << QStringLiteral("어제 같은 시간");
    QTest::newRow("conversionRate-start-23-23:59")
        << conversionRate << QTime(23, 0) << QTime(23, 59) << QStringLiteral("비교: 어제 23:00 ~ 23:59")
        << QStringLiteral("어제 같은 시간 대비") << QStringLiteral("어제 같은 시간");
    QTest::newRow("revenue-00:30") << revenue << QTime(0, 0) << QTime(0, 30)
                                   << QStringLiteral("비교: 어제 00:00 ~ 00:30")
                                   << QStringLiteral("어제 같은 시간 대비") << QStringLiteral("어제 같은 시간");
}

void SageSalesFormatterTest::visitorLabelsNameCompletedHourOnToday()
{
    QFETCH(int, metric);
    QFETCH(QTime, startTime);
    QFETCH(QTime, currentTime);
    QFETCH(QString, expectedCaption);
    QFETCH(QString, expectedSub);
    QFETCH(QString, expectedPreviousLabel);

    const SageSalesMetric salesMetric = static_cast<SageSalesMetric>(metric);
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), startTime, currentTime);
    QCOMPARE(SageSalesFormatter::comparisonCaption(SageSalesPeriod::Today, salesMetric, range), expectedCaption);
    QCOMPARE(SageSalesFormatter::comparisonLabel(salesMetric, range), expectedSub);
    QCOMPARE(SageSalesFormatter::previousPeriodLabel(salesMetric, range), expectedPreviousLabel);
}

void SageSalesFormatterTest::visitorLabelsKeepSelectedHoursAndDays()
{
    const SageSalesPeriodRange selectedHours =
        SageSalesPeriodRange::fromTodayHours(QDate(2026, 10, 7), QTime(9, 0), QTime(13, 0));
    QCOMPARE(SageSalesFormatter::comparisonCaption(SageSalesPeriod::Today, SageSalesMetric::Visitors, selectedHours),
             QStringLiteral("비교: 어제 09:00 ~ 13:00"));
    QCOMPARE(SageSalesFormatter::comparisonLabel(SageSalesMetric::ConversionRate, selectedHours),
             QStringLiteral("어제 같은 시간 대비"));
    QCOMPARE(SageSalesFormatter::previousPeriodLabel(SageSalesMetric::Visitors, selectedHours),
             QStringLiteral("어제 같은 시간"));

    const SageSalesPeriodRange recentWeek = SageSalesPeriodRange::fromRecentDays(7, QDate(2026, 10, 7));
    QCOMPARE(SageSalesFormatter::comparisonCaption(SageSalesPeriod::RecentWeek, SageSalesMetric::Visitors, recentWeek),
             QStringLiteral("09.30 ~ 10.06 (7일) · 비교: 09.23 ~ 09.29"));
    QCOMPARE(SageSalesFormatter::comparisonLabel(SageSalesMetric::Visitors, recentWeek),
             QStringLiteral("이전 7일 대비"));
}

void SageSalesFormatterTest::summaryDeltaIsDashWithoutCompletedHour()
{
    const QList<SageMallSalesDto> salesList = {makeSales(SageMall::Cafe24)};
    const SageSalesPeriodRange firstHour =
        SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(0, 30));
    const SageSalesSummary visitorsSummary(SageSalesMetric::Visitors, SageSalesBasis{}, salesList, firstHour);
    const SageSalesSummary revenueSummary(SageSalesMetric::Revenue, SageSalesBasis{}, salesList, firstHour);

    QCOMPARE(SageSalesFormatter::formatSummaryDelta(visitorsSummary, visitorsSummary.totalChange()),
             QStringLiteral("—"));
    QCOMPARE(SageSalesFormatter::formatSummaryDelta(revenueSummary, revenueSummary.totalChange()),
             QStringLiteral("– 0.0%"));
    QCOMPARE(SageSalesFormatter::summaryDeltaDirection(visitorsSummary, visitorsSummary.totalChange()),
             SageSalesDeltaDirection::NotCompared);
    QCOMPARE(SageSalesFormatter::summaryDeltaDirection(revenueSummary, revenueSummary.totalChange()),
             SageSalesDeltaDirection::Flat);

    const SageSalesPeriodRange lastHour =
        SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(23, 0), QTime(23, 30));
    const SageSalesSummary lastHourSummary(SageSalesMetric::Visitors, SageSalesBasis{}, salesList, lastHour);
    QCOMPARE(SageSalesFormatter::formatSummaryDelta(lastHourSummary, lastHourSummary.totalChange()),
             QStringLiteral("—"));
    QCOMPARE(SageSalesFormatter::summaryDeltaDirection(lastHourSummary, lastHourSummary.totalChange()),
             SageSalesDeltaDirection::NotCompared);
}

void SageSalesFormatterTest::totalLabelNamesSumOrOverall()
{
    QCOMPARE(SageSalesFormatter::totalLabel(SageSalesMetric::Revenue, 4), QStringLiteral("합계 · 4곳"));
    QCOMPARE(SageSalesFormatter::totalLabel(SageSalesMetric::Visitors, 3), QStringLiteral("합계 · 3곳"));
    QCOMPARE(SageSalesFormatter::totalLabel(SageSalesMetric::AverageOrderValue, 0), QStringLiteral("전체 · 0곳"));
    QCOMPARE(SageSalesFormatter::totalLabel(SageSalesMetric::ConversionRate, 3), QStringLiteral("전체 · 3곳"));
}

void SageSalesFormatterTest::joinedMallShortNamesKeepsOrder()
{
    QCOMPARE(SageSalesFormatter::joinedMallShortNames({SageMall::Cafe24, SageMall::Kurly}),
             QStringLiteral("CAFE24 · 마켓컬리"));
    QCOMPARE(SageSalesFormatter::joinedMallShortNames({SageMall::Naver}), QStringLiteral("스마트스토어"));
    QCOMPARE(SageSalesFormatter::joinedMallShortNames({}), QString());
}

void SageSalesFormatterTest::totalLabelFormsShortenInDesignOrder()
{
    const QStringList forms =
        totalLabelFormsOf(SageSalesMetric::Visitors, {SageMall::Cafe24},
                          makeStatuses(SageMallSalesState::NotProvided, SageMallSalesState::NotProvided,
                                       SageMallSalesState::Normal, SageMallSalesState::Unlinked));

    QCOMPARE(forms, QStringList({QStringLiteral("합계 · 1곳 (스마트스토어 · 쿠팡 윙 · 마켓컬리 제외)"),
                                 QStringLiteral("합계 · 1곳 (1곳 미연동 · 2곳 미제공)"),
                                 QStringLiteral("합계 · 1곳 (3곳 제외)"), QStringLiteral("합계 · 1곳")}));
}

void SageSalesFormatterTest::totalLabelFormsCountStatesInDesignOrder()
{
    const QStringList everyStateForms =
        totalLabelFormsOf(SageSalesMetric::ConversionRate, {SageMall::Naver},
                          makeStatuses(SageMallSalesState::Normal, SageMallSalesState::EmptyRange,
                                       SageMallSalesState::Error, SageMallSalesState::Loading));
    QCOMPARE(everyStateForms.at(1), QStringLiteral("전체 · 1곳 (1곳 불러오는 중 · 1곳 연동 오류 · 1곳 범위 없음)"));
    QCOMPARE(everyStateForms.at(2), QStringLiteral("전체 · 1곳 (3곳 제외)"));

    const QStringList singleStateForms =
        totalLabelFormsOf(SageSalesMetric::Visitors, {SageMall::Cafe24, SageMall::Kurly},
                          makeStatuses(SageMallSalesState::NotProvided, SageMallSalesState::NotProvided,
                                       SageMallSalesState::Normal, SageMallSalesState::Normal));
    QCOMPARE(singleStateForms.at(1), QStringLiteral("합계 · 2곳 (2곳 미제공)"));

    const QStringList unlinkedFirstForms =
        totalLabelFormsOf(SageSalesMetric::Revenue, {SageMall::Naver},
                          makeStatuses(SageMallSalesState::Normal, SageMallSalesState::Error,
                                       SageMallSalesState::Unlinked, SageMallSalesState::Normal));
    QCOMPARE(unlinkedFirstForms.at(1), QStringLiteral("합계 · 1곳 (1곳 미연동 · 1곳 불러오는 중 · 1곳 연동 오류)"));
}

void SageSalesFormatterTest::totalLabelFormsCountErrorKindsSeparately()
{
    QList<SageMallSalesStatusDto> statuses = makeStatuses(SageMallSalesState::Normal, SageMallSalesState::Error,
                                                          SageMallSalesState::Error, SageMallSalesState::Unlinked);
    statuses[1].m_errorKind = SageMallErrorKind::RocketGrowth;

    const QStringList forms = totalLabelFormsOf(SageSalesMetric::Revenue, {SageMall::Naver}, statuses);

    QCOMPARE(forms, QStringList({QStringLiteral("합계 · 1곳 (쿠팡 윙 · CAFE24 · 마켓컬리 제외)"),
                                 QStringLiteral("합계 · 1곳 (1곳 미연동 · 1곳 연동 오류 · 1곳 로켓그로스 오류)"),
                                 QStringLiteral("합계 · 1곳 (3곳 제외)"), QStringLiteral("합계 · 1곳")}));

    statuses[2].m_errorKind = SageMallErrorKind::RocketGrowth;
    QCOMPARE(totalLabelFormsOf(SageSalesMetric::Revenue, {SageMall::Naver}, statuses).at(1),
             QStringLiteral("합계 · 1곳 (1곳 미연동 · 2곳 로켓그로스 오류)"));
}

void SageSalesFormatterTest::totalLabelFormsKeepHeadOnlyWithoutExclusion()
{
    QCOMPARE(totalLabelFormsOf(SageSalesMetric::Revenue, SAGE_MALLS,
                               makeStatuses(SageMallSalesState::Normal, SageMallSalesState::Normal,
                                            SageMallSalesState::Normal, SageMallSalesState::Normal)),
             QStringList({QStringLiteral("합계 · 4곳")}));
    QCOMPARE(totalLabelFormsOf(SageSalesMetric::AverageOrderValue, {},
                               makeStatuses(SageMallSalesState::Error, SageMallSalesState::Unlinked,
                                            SageMallSalesState::Loading, SageMallSalesState::Error)),
             QStringList({QStringLiteral("전체 · 0곳")}));
}

void SageSalesFormatterTest::mallStateCauseMatchesDesign()
{
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(0, 0));
    SageMallSalesStatusDto status;
    status.m_state = SageMallSalesState::Error;
    status.m_errorCause = QStringLiteral("인증 만료 (HTTP 401)");
    QCOMPARE(SageSalesFormatter::mallStateCause(status, range), QStringLiteral("인증 만료 (HTTP 401)"));
    status.m_state = SageMallSalesState::Unlinked;
    QCOMPARE(SageSalesFormatter::mallStateCause(status, range), QStringLiteral("설정 파일에 연동 정보 없음"));
    status.m_state = SageMallSalesState::NotProvided;
    QCOMPARE(SageSalesFormatter::mallStateCause(status, range), QStringLiteral("API에 해당 지표 없음"));
    status.m_state = SageMallSalesState::EmptyRange;
    QCOMPARE(SageSalesFormatter::mallStateCause(status, range), QStringLiteral("00:00 ~ 00:00 · 요청 안 함"));
    status.m_state = SageMallSalesState::Loading;
    QCOMPARE(SageSalesFormatter::mallStateCause(status, range), QStringLiteral("요청 중"));
    status.m_state = SageMallSalesState::Normal;
    QCOMPARE(SageSalesFormatter::mallStateCause(status, range), QString());
}

void SageSalesFormatterTest::singleLineCauseJoinsLinesWithMiddleDot_data()
{
    QTest::addColumn<QString>("cause");
    QTest::addColumn<QString>("expected");

    QTest::newRow("one line") << QStringLiteral("인증 만료 (HTTP 401)") << QStringLiteral("인증 만료 (HTTP 401)");
    QTest::newRow("blank line before server reply") << QStringLiteral("연결 실패 (HTTP 500)\n\n서버 응답: oops")
                                                    << QStringLiteral("연결 실패 (HTTP 500) · 서버 응답: oops");
    QTest::newRow("spaces and carriage returns")
        << QStringLiteral("  a   b \r\n\n\t \n c\r\n") << QStringLiteral("a b · c");
    QTest::newRow("empty") << QString() << QString();
}

void SageSalesFormatterTest::singleLineCauseJoinsLinesWithMiddleDot()
{
    QFETCH(QString, cause);
    QFETCH(QString, expected);

    QCOMPARE(SageSalesFormatter::singleLineCause(cause), expected);
}

void SageSalesFormatterTest::mallErrorCauseIsShortCauseOfErrorStateOnly()
{
    SageMallSalesStatusDto status;
    status.m_state = SageMallSalesState::Error;
    status.m_errorCause = QStringLiteral("인증 만료 (HTTP 401)");
    status.m_errorDetail = QStringLiteral("Key=code Value=401 (number)");
    status.m_errorRequest = QStringLiteral("로켓그로스 paidDateFrom=20261020 paidDateTo=20261021 · 1쪽");
    status.m_errorServerResponse = QStringLiteral("{\"code\": 401}");
    QCOMPARE(SageSalesFormatter::mallErrorCause(status), QStringLiteral("인증 만료 (HTTP 401)"));
    status.m_state = SageMallSalesState::Unlinked;
    QCOMPARE(SageSalesFormatter::mallErrorCause(status), QString());
}

void SageSalesFormatterTest::joinedErrorTextJoinsWithOneSpaceAndSkipsEmptyText_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("addedText");
    QTest::addColumn<QString>("expected");

    QTest::newRow("both") << QStringLiteral("설정 파일 저장 실패.") << QStringLiteral("File=/settings/sageremy.ini")
                          << QStringLiteral("설정 파일 저장 실패. File=/settings/sageremy.ini");
    QTest::newRow("detail then id") << QStringLiteral("Key=items Value=3 (number)")
                                    << QStringLiteral("OrderId=20261020-0000001")
                                    << QStringLiteral("Key=items Value=3 (number) OrderId=20261020-0000001");
    QTest::newRow("no added text") << QStringLiteral("인증 만료 (HTTP 401)") << QString()
                                   << QStringLiteral("인증 만료 (HTTP 401)");
    QTest::newRow("no text") << QString() << QStringLiteral("OrderId=1") << QStringLiteral("OrderId=1");
    QTest::newRow("percent kept") << QStringLiteral("100% %1") << QStringLiteral("Value=%2")
                                  << QStringLiteral("100% %1 Value=%2");
}

void SageSalesFormatterTest::joinedErrorTextJoinsWithOneSpaceAndSkipsEmptyText()
{
    QFETCH(QString, text);
    QFETCH(QString, addedText);
    QFETCH(QString, expected);

    QCOMPARE(SageSalesFormatter::joinedErrorText(text, addedText), expected);
}

void SageSalesFormatterTest::emptyRangeCauseWritesRangeTime()
{
    SageMallSalesStatusDto status;
    status.m_state = SageMallSalesState::EmptyRange;
    QCOMPARE(SageSalesFormatter::mallStateCause(
                 status, SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(14, 0), QTime(14, 0))),
             QStringLiteral("14:00 ~ 14:00 · 요청 안 함"));
}

void SageSalesFormatterTest::dayBinLabelsMatchDesign()
{
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7));
    QCOMPARE(SageSalesFormatter::binAxisLabel(range, 0), QStringLiteral("09.07"));
    QCOMPARE(SageSalesFormatter::binAxisLabel(range, 7), QStringLiteral("09.14"));
    QCOMPARE(SageSalesFormatter::binAxisLabel(range, 29), QStringLiteral("10.06"));
    QCOMPARE(SageSalesFormatter::binTitle(range, 0), QStringLiteral("09.07 (월)"));
    QCOMPARE(SageSalesFormatter::binTitle(range, 26), QStringLiteral("10.03 (토)"));
    QCOMPARE(SageSalesFormatter::binTitle(range, 29), QStringLiteral("10.06 (화)"));
}

void SageSalesFormatterTest::hourBinLabelsMatchDesign()
{
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(14, 32));
    QCOMPARE(SageSalesFormatter::binAxisLabel(range, 0), QStringLiteral("0시"));
    QCOMPARE(SageSalesFormatter::binAxisLabel(range, 14), QStringLiteral("14시"));
    QCOMPARE(SageSalesFormatter::binTitle(range, 0), QStringLiteral("00:00 ~ 01:00"));
    QCOMPARE(SageSalesFormatter::binTitle(range, 9), QStringLiteral("09:00 ~ 10:00"));
    QCOMPARE(SageSalesFormatter::binTitle(range, 14), QStringLiteral("14:00 ~ 14:32"));

    const SageSalesPeriodRange firstHour =
        SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(0, 12));
    QCOMPARE(SageSalesFormatter::binAxisLabel(firstHour, 0), QStringLiteral("0시"));
    QCOMPARE(SageSalesFormatter::binTitle(firstHour, 0), QStringLiteral("00:00 ~ 00:12"));
}

void SageSalesFormatterTest::selectedHourBinLabelsStartAtStartHour()
{
    const SageSalesPeriodRange hours =
        SageSalesPeriodRange::fromTodayHours(QDate(2026, 10, 7), QTime(9, 0), QTime(13, 0));
    QCOMPARE(SageSalesFormatter::binAxisLabel(hours, 0), QStringLiteral("9시"));
    QCOMPARE(SageSalesFormatter::binAxisLabel(hours, 3), QStringLiteral("12시"));
    QCOMPARE(SageSalesFormatter::binTitle(hours, 0), QStringLiteral("09:00 ~ 10:00"));
    QCOMPARE(SageSalesFormatter::binTitle(hours, 3), QStringLiteral("12:00 ~ 13:00"));

    const SageSalesPeriodRange untilNow =
        SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(9, 0), QTime(14, 32));
    QCOMPARE(SageSalesFormatter::binAxisLabel(untilNow, 5), QStringLiteral("14시"));
    QCOMPARE(SageSalesFormatter::binTitle(untilNow, 5), QStringLiteral("14:00 ~ 14:32"));
}

void SageSalesFormatterTest::periodFieldTextMatchesDesign()
{
    const SageSalesPeriodRange today = SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(14, 32));
    QCOMPARE(SageSalesFormatter::periodFieldText(today), QStringLiteral("00:00 ~ 현재 14:32"));

    const SageSalesPeriodRange custom = SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 23), QDate(2026, 10, 6));
    QCOMPARE(SageSalesFormatter::periodFieldText(custom), QStringLiteral("2026.09.23 ~ 2026.10.06"));
}

void SageSalesFormatterTest::periodFieldTextMarksOnlyEndAsCurrent()
{
    const QDate referenceDate(2026, 10, 7);
    const QTime onTheHour(14, 0);
    QCOMPARE(
        SageSalesFormatter::periodFieldText(SageSalesPeriodRange::fromToday(referenceDate, QTime(0, 0), onTheHour)),
        QStringLiteral("00:00 ~ 현재 14:00"));
    QCOMPARE(SageSalesFormatter::periodFieldText(SageSalesPeriodRange::fromToday(referenceDate, onTheHour, onTheHour)),
             QStringLiteral("14:00 ~ 현재 14:00"));
    QCOMPARE(SageSalesFormatter::periodFieldText(
                 SageSalesPeriodRange::fromTodayHours(referenceDate, QTime(0, 0), onTheHour)),
             QStringLiteral("00:00 ~ 14:00"));

    const QTime midnight(0, 0);
    QCOMPARE(SageSalesFormatter::periodFieldText(SageSalesPeriodRange::fromToday(referenceDate, midnight, midnight)),
             QStringLiteral("00:00 ~ 현재 00:00"));
}

void SageSalesFormatterTest::periodFieldTextWritesSelectedHours()
{
    const QDate referenceDate(2026, 10, 7);
    QCOMPARE(SageSalesFormatter::periodFieldText(
                 SageSalesPeriodRange::fromTodayHours(referenceDate, QTime(9, 0), QTime(13, 0))),
             QStringLiteral("09:00 ~ 13:00"));
    QCOMPARE(
        SageSalesFormatter::periodFieldText(SageSalesPeriodRange::fromToday(referenceDate, QTime(9, 0), QTime(14, 32))),
        QStringLiteral("09:00 ~ 현재 14:32"));
}

void SageSalesFormatterTest::customFieldTextLeavesEndOpenWithoutLastDate()
{
    QCOMPARE(SageSalesFormatter::customFieldText(QDate(2023, 12, 5), QDate()), QStringLiteral("2023.12.05 ~"));
    QCOMPARE(SageSalesFormatter::customFieldText(QDate(2026, 9, 7), QDate(2026, 10, 6)),
             QStringLiteral("2026.09.07 ~ 2026.10.06"));
}

void SageSalesFormatterTest::periodCaptionMatchesDesign()
{
    const QDate referenceDate(2026, 10, 7);
    QCOMPARE(SageSalesFormatter::periodCaption(
                 SageSalesPeriod::Today, SageSalesPeriodRange::fromToday(referenceDate, QTime(0, 0), QTime(14, 32))),
             QStringLiteral("비교: 어제 00:00 ~ 14:32"));
    QCOMPARE(SageSalesFormatter::periodCaption(SageSalesPeriod::RecentWeek,
                                               SageSalesPeriodRange::fromRecentDays(7, referenceDate)),
             QStringLiteral("09.30 ~ 10.06 (7일) · 비교: 09.23 ~ 09.29"));
    QCOMPARE(SageSalesFormatter::periodCaption(SageSalesPeriod::RecentMonth,
                                               SageSalesPeriodRange::fromRecentDays(30, referenceDate)),
             QStringLiteral("09.07 ~ 10.06 (30일) · 비교: 08.08 ~ 09.06"));
    QCOMPARE(SageSalesFormatter::periodCaption(
                 SageSalesPeriod::Custom, SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 23), QDate(2026, 10, 6))),
             QStringLiteral("14일 · 비교: 2026.09.09 ~ 2026.09.22"));
}

void SageSalesFormatterTest::periodCaptionKeepsOnTheHourRange()
{
    const QDate referenceDate(2026, 10, 7);
    QCOMPARE(SageSalesFormatter::periodCaption(
                 SageSalesPeriod::Today, SageSalesPeriodRange::fromToday(referenceDate, QTime(0, 0), QTime(14, 0))),
             QStringLiteral("비교: 어제 00:00 ~ 14:00"));
    QCOMPARE(SageSalesFormatter::periodCaption(
                 SageSalesPeriod::Today, SageSalesPeriodRange::fromToday(referenceDate, QTime(14, 0), QTime(14, 0))),
             QStringLiteral("선택한 범위가 비어 있습니다"));
    QCOMPARE(SageSalesFormatter::periodCaption(
                 SageSalesPeriod::Today, SageSalesPeriodRange::fromToday(referenceDate, QTime(0, 0), QTime(0, 0))),
             QStringLiteral("선택한 범위가 비어 있습니다"));
}

void SageSalesFormatterTest::periodCaptionWritesSelectedHours()
{
    const QDate referenceDate(2026, 10, 7);
    QCOMPARE(SageSalesFormatter::periodCaption(SageSalesPeriod::Today, SageSalesPeriodRange::fromTodayHours(
                                                                           referenceDate, QTime(9, 0), QTime(13, 0))),
             QStringLiteral("비교: 어제 09:00 ~ 13:00"));
    QCOMPARE(SageSalesFormatter::periodCaption(
                 SageSalesPeriod::Today, SageSalesPeriodRange::fromToday(referenceDate, QTime(9, 0), QTime(14, 32))),
             QStringLiteral("비교: 어제 09:00 ~ 14:32"));
}

void SageSalesFormatterTest::emptyRangeChartBodyWritesRangeTime()
{
    const QDate referenceDate(2026, 10, 7);
    QCOMPARE(SageSalesFormatter::emptyRangeChartBody(
                 SageSalesPeriodRange::fromToday(referenceDate, QTime(0, 0), QTime(0, 0))),
             QStringLiteral("00:00 ~ 00:00 — 00:01부터 값이 표시됩니다"));
    QCOMPARE(SageSalesFormatter::emptyRangeChartBody(
                 SageSalesPeriodRange::fromToday(referenceDate, QTime(14, 0), QTime(14, 0))),
             QStringLiteral("14:00 ~ 14:00 — 14:01부터 값이 표시됩니다"));
}

void SageSalesFormatterTest::customRangeHintWithStartOnlyShowsLimit()
{
    QCOMPARE(SageSalesFormatter::customRangeHint(QDate(2023, 12, 5), QDate(), QDate(2026, 10, 7)),
             QStringLiteral("종료일을 고르세요 — 최대 366일 (2022.12.06 ~ 2024.12.04)"));
    QCOMPARE(SageSalesFormatter::customRangeHint(QDate(2026, 3, 10), QDate(), QDate(2026, 10, 7)),
             QStringLiteral("종료일을 고르세요 — 최대 365일 (2025.03.11 ~ 2026.10.07)"));
    QCOMPARE(SageSalesFormatter::customRangeHint(QDate(2016, 6, 1), QDate(), QDate(2026, 10, 7)),
             QStringLiteral("종료일을 고르세요 — 최대 365일 (2016.01.01 ~ 2017.05.31)"));
}

void SageSalesFormatterTest::customRangeHintWithBothDatesShowsDayCount()
{
    QCOMPARE(SageSalesFormatter::customRangeHint(QDate(2026, 9, 23), QDate(2026, 10, 6), QDate(2026, 10, 7)),
             QStringLiteral("14일 선택 · 최대 365일 (윤년 포함 시 366일)"));
}

void SageSalesFormatterTest::hourLabelWritesTimeOnly()
{
    QCOMPARE(SageSalesFormatter::hourLabel(QTime(0, 0)), QStringLiteral("00:00"));
    QCOMPARE(SageSalesFormatter::hourLabel(QTime(14, 0)), QStringLiteral("14:00"));
}

void SageSalesFormatterTest::currentTimeLabelMarksCurrentTime()
{
    QCOMPARE(SageSalesFormatter::currentTimeLabel(QTime(14, 32)), QStringLiteral("현재 14:32"));
    QCOMPARE(SageSalesFormatter::currentTimeLabel(QTime(0, 0)), QStringLiteral("현재 00:00"));
}

void SageSalesFormatterTest::calendarTitlesMatchDesign()
{
    QCOMPARE(SageSalesFormatter::calendarMonthTitle(QDate(2026, 10, 1)), QStringLiteral("2026년 10월"));
    QCOMPARE(SageSalesFormatter::calendarMonthTitle(QDate(2026, 9, 1)), QStringLiteral("2026년 9월"));
    QCOMPARE(SageSalesFormatter::todayPopupTitle(QDate(2026, 10, 7)), QStringLiteral("오늘 · 2026.10.07 (수)"));
}

void SageSalesFormatterTest::shippingFeeBasisNoteMatchesDesign()
{
    QCOMPARE(SageSalesFormatter::shippingFeeBasisNote(SageSalesMetric::Revenue),
             QStringLiteral("결제 금액에 배송비를 더합니다"));
    QCOMPARE(SageSalesFormatter::shippingFeeBasisNote(SageSalesMetric::AverageOrderValue),
             QStringLiteral("상품결제단가는 늘 배송비를 빼고 계산합니다"));
    QCOMPARE(SageSalesFormatter::shippingFeeBasisNote(SageSalesMetric::ConversionRate),
             QStringLiteral("구매전환율에는 적용되지 않습니다"));
    QCOMPARE(SageSalesFormatter::shippingFeeBasisNote(SageSalesMetric::Visitors),
             QStringLiteral("방문고객수에는 적용되지 않습니다"));
}

void SageSalesFormatterTest::salesBasisLabelMatchesDesign_data()
{
    QTest::addColumn<int>("metric");
    QTest::addColumn<bool>("isRefundDeducted");
    QTest::addColumn<bool>("isShippingFeeIncluded");
    QTest::addColumn<QString>("expected");

    const int revenue = static_cast<int>(SageSalesMetric::Revenue);
    const int averageOrderValue = static_cast<int>(SageSalesMetric::AverageOrderValue);
    const int conversionRate = static_cast<int>(SageSalesMetric::ConversionRate);
    QTest::newRow("revenue-default") << revenue << true << false << QStringLiteral("취소·반품 차감 · 배송비 제외");
    QTest::newRow("revenue-both") << revenue << true << true << QStringLiteral("취소·반품 차감 · 배송비 포함");
    QTest::newRow("revenue-none") << revenue << false << false << QStringLiteral("취소·반품 포함 · 배송비 제외");
    QTest::newRow("revenue-shipping") << revenue << false << true << QStringLiteral("취소·반품 포함 · 배송비 포함");
    QTest::newRow("averageOrderValue-deducted")
        << averageOrderValue << true << true << QStringLiteral("취소·반품 차감");
    QTest::newRow("averageOrderValue-included")
        << averageOrderValue << false << true << QStringLiteral("취소·반품 포함");
    QTest::newRow("conversionRate-deducted") << conversionRate << true << false << QStringLiteral("취소·반품 차감");
}

void SageSalesFormatterTest::salesBasisLabelMatchesDesign()
{
    QFETCH(int, metric);
    QFETCH(bool, isRefundDeducted);
    QFETCH(bool, isShippingFeeIncluded);
    QFETCH(QString, expected);
    SageSalesBasis basis;
    basis.m_isRefundDeducted = isRefundDeducted;
    basis.m_isShippingFeeIncluded = isShippingFeeIncluded;

    QCOMPARE(SageSalesFormatter::salesBasisLabel(static_cast<SageSalesMetric>(metric), basis), expected);
}

void SageSalesFormatterTest::dateTimeLabelsMatchDesign()
{
    const QDateTime dateTime(QDate(2026, 10, 7), QTime(14, 32), kstTimeZone());

    QCOMPARE(SageSalesFormatter::dateTimeLabel(dateTime), QStringLiteral("2026.10.07 14:32"));
    QCOMPARE(SageSalesFormatter::shortDateTimeLabel(dateTime), QStringLiteral("10.07 14:32"));
}

void SageSalesFormatterTest::dateTimeLabelsShowKstInAnyProcessTimeZone_data()
{
    SageTestTimeZone::addNonKstTimeZoneRows();
}

void SageSalesFormatterTest::dateTimeLabelsShowKstInAnyProcessTimeZone()
{
    QFETCH(QByteArray, timeZone);
    QFETCH(int, januaryOffsetSeconds);
    const SageTestTimeZone::SageTestTimeZoneScope timeZoneScope(timeZone);
    QCOMPARE(SageTestTimeZone::localJanuaryOffsetSeconds(), januaryOffsetSeconds);
    const QDateTime utcEvening(QDate(2026, 10, 7), QTime(20, 0), QTimeZone::UTC);

    QCOMPARE(SageSalesFormatter::dateTimeLabel(utcEvening), QStringLiteral("2026.10.08 05:00"));
    QCOMPARE(SageSalesFormatter::shortDateTimeLabel(utcEvening), QStringLiteral("10.08 05:00"));
    QCOMPARE(SageSalesFormatter::kstDateTimeText(utcEvening, QStringLiteral("MM.dd")), QStringLiteral("10.08"));
}

void SageSalesFormatterTest::errorReportTextListsEveryErrorMallInDesignOrder()
{
    SageMallSalesStatusDto naver;
    naver.m_mall = SageMall::Naver;
    naver.m_state = SageMallSalesState::Error;
    naver.m_errorCause = QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.");
    naver.m_lastSuccess = QDateTime(QDate(2026, 10, 6), QTime(23, 10), kstTimeZone());
    naver.m_errorServerResponse = QStringLiteral("{\"code\": 401,\n \"message\": \"Unauthorized\"}");
    naver.m_errorServerResponseState = SageMallServerResponseState::Raw;
    SageMallSalesStatusDto coupang;
    coupang.m_mall = SageMall::Coupang;
    coupang.m_state = SageMallSalesState::Error;
    coupang.m_errorKind = SageMallErrorKind::RocketGrowth;
    coupang.m_errorCause = QStringLiteral("인증 만료 (HTTP 401)");
    coupang.m_errorDetail = QStringLiteral("Key=order_count Expected=42 Received=40");
    coupang.m_errorRequest = QStringLiteral("로켓그로스 paidDateFrom=20260907 paidDateTo=20261006 · 1쪽");
    coupang.m_lastSuccess = QDateTime(QDate(2026, 10, 6), QTime(22, 40), kstTimeZone());
    coupang.m_errorServerResponse = QStringLiteral("{\"code\": 401}");
    coupang.m_errorServerResponseState = SageMallServerResponseState::Raw;

    QCOMPARE(SageSalesFormatter::errorReportText({naver, coupang}, QStringLiteral("09.08 ~ 10.07 (30일)"),
                                                 QDateTime(QDate(2026, 10, 7), QTime(14, 32), kstTimeZone()),
                                                 QStringLiteral("1.2.3")),
             QStringLiteral("SageRemy 오류 상세 · 2026.10.07 14:32 · 버전 1.2.3\n"
                            "\n"
                            "기간: 09.08 ~ 10.07 (30일)\n"
                            "\n"
                            "[네이버 스마트스토어] 연동 오류\n"
                            "원인: 키 또는 인증 정보가 올바르지 않습니다.\n"
                            "마지막 성공: 10.06 23:10\n"
                            "서버 응답:\n"
                            "{\"code\": 401,\n"
                            " \"message\": \"Unauthorized\"}\n"
                            "\n"
                            "[쿠팡 윙] 로켓그로스 오류\n"
                            "원인: 인증 만료 (HTTP 401)\n"
                            "세부: Key=order_count Expected=42 Received=40\n"
                            "요청: 로켓그로스 paidDateFrom=20260907 paidDateTo=20261006 · 1쪽\n"
                            "마지막 성공: 10.06 22:40\n"
                            "서버 응답:\n"
                            "{\"code\": 401}"));
}

void SageSalesFormatterTest::errorReportTextMarksMissingServerResponse()
{
    SageMallSalesStatusDto cafe24;
    cafe24.m_mall = SageMall::Cafe24;
    cafe24.m_state = SageMallSalesState::Error;
    cafe24.m_errorCause = QStringLiteral("네트워크 연결 실패");

    QCOMPARE(SageSalesFormatter::errorReportText({cafe24}, QStringLiteral("비교: 어제 00:00 ~ 현재 14:32"),
                                                 QDateTime(QDate(2026, 10, 7), QTime(9, 5), kstTimeZone()),
                                                 QStringLiteral("0.1.0")),
             QStringLiteral("SageRemy 오류 상세 · 2026.10.07 09:05 · 버전 0.1.0\n"
                            "\n"
                            "기간: 비교: 어제 00:00 ~ 현재 14:32\n"
                            "\n"
                            "[CAFE24 자사몰] 연동 오류\n"
                            "원인: 네트워크 연결 실패\n"
                            "서버 응답:\n"
                            "(없음)"));
}

void SageSalesFormatterTest::formatByteSizeWritesBytesThenRoundedKilobytesThenMegabytes_data()
{
    QTest::addColumn<qint64>("byteCount");
    QTest::addColumn<QString>("expected");

    QTest::newRow("0 bytes") << static_cast<qint64>(0) << QStringLiteral("0 B");
    QTest::newRow("301 bytes") << static_cast<qint64>(301) << QStringLiteral("301 B");
    QTest::newRow("1023 bytes") << static_cast<qint64>(1023) << QStringLiteral("1,023 B");
    QTest::newRow("1024 bytes") << static_cast<qint64>(1024) << QStringLiteral("1 KB");
    QTest::newRow("1536 bytes rounds half up") << static_cast<qint64>(1536) << QStringLiteral("2 KB");
    QTest::newRow("design 412 KB") << static_cast<qint64>(421888) << QStringLiteral("412 KB");
    QTest::newRow("1048575 bytes stays KB") << static_cast<qint64>(1048575) << QStringLiteral("1,024 KB");
    QTest::newRow("1048576 bytes") << static_cast<qint64>(1048576) << QStringLiteral("1.0 MB");
    QTest::newRow("1000 MB keeps plain decimal") << static_cast<qint64>(1048576000) << QStringLiteral("1000.0 MB");
    QTest::newRow("1.5 MB") << static_cast<qint64>(1572864) << QStringLiteral("1.5 MB");
}

void SageSalesFormatterTest::formatByteSizeWritesBytesThenRoundedKilobytesThenMegabytes()
{
    QFETCH(qint64, byteCount);
    QFETCH(QString, expected);

    QCOMPARE(SageSalesFormatter::formatByteSize(byteCount), expected);
}

void SageSalesFormatterTest::serverResponseTextsMatchDesignForEachState_data()
{
    QTest::addColumn<SageMallServerResponseState>("state");
    QTest::addColumn<QString>("serverResponse");
    QTest::addColumn<std::optional<qint64>>("bytes");
    QTest::addColumn<QString>("detail");
    QTest::addColumn<QString>("expectedBoxText");
    QTest::addColumn<QString>("expectedReportText");

    QTest::newRow("raw") << SageMallServerResponseState::Raw << QStringLiteral("{\"code\": 401,\n \"x\": 1}")
                         << std::optional<qint64>() << QStringLiteral("Key=code")
                         << QStringLiteral("{\"code\": 401,\n \"x\": 1}")
                         << QStringLiteral("{\"code\": 401,\n \"x\": 1}");
    QTest::newRow("raw but empty") << SageMallServerResponseState::Raw << QString() << std::optional<qint64>()
                                   << QString() << QStringLiteral("서버가 응답 내용을 보내지 않았습니다.")
                                   << QStringLiteral("(없음)");
    QTest::newRow("missing") << SageMallServerResponseState::Missing << QString() << std::optional<qint64>()
                             << QStringLiteral("Mall=naver") << QStringLiteral("서버가 응답 내용을 보내지 않았습니다.")
                             << QStringLiteral("(없음)");
    QTest::newRow("too long with size and detail")
        << SageMallServerResponseState::TooLong << QString() << std::optional<qint64>(421888)
        << QStringLiteral("Key=paidAt Value=null")
        << QStringLiteral("응답은 정상으로 받았지만 300자가 넘어(412 KB) 담지 않았습니다.\n"
                          "문제가 된 값은 위 「세부」 줄에 있습니다.")
        << QStringLiteral("(정상으로 받음 · 412 KB · 300자 넘어 담지 않음)");
    QTest::newRow("too long in bytes without detail")
        << SageMallServerResponseState::TooLong << QString() << std::optional<qint64>(412) << QString()
        << QStringLiteral("응답은 정상으로 받았지만 300자가 넘어(412 B) 담지 않았습니다.")
        << QStringLiteral("(정상으로 받음 · 412 B · 300자 넘어 담지 않음)");
    QTest::newRow("too long in megabytes")
        << SageMallServerResponseState::TooLong << QString() << std::optional<qint64>(1572864) << QString()
        << QStringLiteral("응답은 정상으로 받았지만 300자가 넘어(1.5 MB) 담지 않았습니다.")
        << QStringLiteral("(정상으로 받음 · 1.5 MB · 300자 넘어 담지 않음)");
    QTest::newRow("too long without size")
        << SageMallServerResponseState::TooLong << QString() << std::optional<qint64>() << QString()
        << QStringLiteral("응답은 정상으로 받았지만 300자가 넘어 담지 않았습니다.")
        << QStringLiteral("(정상으로 받음 · 300자 넘어 담지 않음)");
    QTest::newRow("combined with detail")
        << SageMallServerResponseState::Combined << QString() << std::optional<qint64>()
        << QStringLiteral("Key=orders/count Expected=2 Received=1")
        << QStringLiteral("여러 응답을 합쳐 비교한 결과라 응답 원문은 담지 않았습니다.\n"
                          "문제가 된 값은 위 「세부」 줄에 있습니다.")
        << QStringLiteral("(정상으로 받음 · 여러 응답 비교 · 담지 않음)");
    QTest::newRow("combined without detail")
        << SageMallServerResponseState::Combined << QString() << std::optional<qint64>() << QString()
        << QStringLiteral("여러 응답을 합쳐 비교한 결과라 응답 원문은 담지 않았습니다.")
        << QStringLiteral("(정상으로 받음 · 여러 응답 비교 · 담지 않음)");
    QTest::newRow("app error with detail") << SageMallServerResponseState::NotApplicable << QString()
                                           << std::optional<qint64>() << QStringLiteral("File=/settings/sageremy.ini")
                                           << QStringLiteral("서버와 관계없이 SageRemy 안에서 난 오류입니다.\n"
                                                             "원인이 된 파일 · 값은 위 「세부」 줄에 있습니다.")
                                           << QStringLiteral("(해당 없음 · 앱 안에서 난 오류)");
    QTest::newRow("app error without detail")
        << SageMallServerResponseState::NotApplicable << QString() << std::optional<qint64>() << QString()
        << QStringLiteral("서버와 관계없이 SageRemy 안에서 난 오류입니다.")
        << QStringLiteral("(해당 없음 · 앱 안에서 난 오류)");
}

void SageSalesFormatterTest::serverResponseTextsMatchDesignForEachState()
{
    QFETCH(SageMallServerResponseState, state);
    QFETCH(QString, serverResponse);
    QFETCH(std::optional<qint64>, bytes);
    QFETCH(QString, detail);
    QFETCH(QString, expectedBoxText);
    QFETCH(QString, expectedReportText);
    SageMallSalesStatusDto status;
    status.m_state = SageMallSalesState::Error;
    status.m_errorServerResponseState = state;
    status.m_errorServerResponse = serverResponse;
    status.m_errorServerResponseBytes = bytes;
    status.m_errorDetail = detail;

    QCOMPARE(SageSalesFormatter::serverResponseBoxText(status), expectedBoxText);
    QCOMPARE(SageSalesFormatter::serverResponseReportText(status), expectedReportText);
}

void SageSalesFormatterTest::errorReportTextWritesServerResponseStateNote()
{
    SageMallSalesStatusDto cafe24;
    cafe24.m_mall = SageMall::Cafe24;
    cafe24.m_state = SageMallSalesState::Error;
    cafe24.m_errorCause = QStringLiteral("연동 정보를 저장하지 못했습니다.");
    cafe24.m_errorDetail = QStringLiteral("File=/settings/sageremy.ini");
    cafe24.m_errorServerResponseState = SageMallServerResponseState::NotApplicable;
    SageMallSalesStatusDto coupang;
    coupang.m_mall = SageMall::Coupang;
    coupang.m_state = SageMallSalesState::Error;
    coupang.m_errorCause = QStringLiteral("쿠팡 결제 시각을 읽을 수 없습니다.");
    coupang.m_errorServerResponseState = SageMallServerResponseState::TooLong;
    coupang.m_errorServerResponseBytes = 421888;

    QCOMPARE(SageSalesFormatter::errorReportText({coupang, cafe24}, QStringLiteral("기간"),
                                                 QDateTime(QDate(2026, 10, 7), QTime(9, 5), kstTimeZone()),
                                                 QStringLiteral("0.1.0")),
             QStringLiteral("SageRemy 오류 상세 · 2026.10.07 09:05 · 버전 0.1.0\n"
                            "\n"
                            "기간: 기간\n"
                            "\n"
                            "[쿠팡 윙] 연동 오류\n"
                            "원인: 쿠팡 결제 시각을 읽을 수 없습니다.\n"
                            "서버 응답:\n"
                            "(정상으로 받음 · 412 KB · 300자 넘어 담지 않음)\n"
                            "\n"
                            "[CAFE24 자사몰] 연동 오류\n"
                            "원인: 연동 정보를 저장하지 못했습니다.\n"
                            "세부: File=/settings/sageremy.ini\n"
                            "서버 응답:\n"
                            "(해당 없음 · 앱 안에서 난 오류)"));
}

QTEST_GUILESS_MAIN(SageSalesFormatterTest)

#include "SageSalesFormatterTest.moc"
