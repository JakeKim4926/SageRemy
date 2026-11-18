#include "ui/widgets/SageSalesTrendCard.h"

#include "SageTestDashboardSales.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageSalesChartLegend.h"
#include "ui/widgets/SageSalesTrendChart.h"

#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QDate>
#include <QEvent>
#include <QHelpEvent>
#include <QLabel>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>
#include <QToolTip>

using SageTestDashboardSales::allStatuses;
using SageTestDashboardSales::designRecentSales;
using SageTestDashboardSales::designTodaySales;
using SageTestDashboardSales::statusesOf;

namespace {

SageSalesPeriodRange monthRange()
{
    return SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7));
}

QStringList legendTexts(const SageSalesTrendCard& card)
{
    QStringList texts;
    for (const SageSalesLegendItem& item : card.legendItems()) {
        texts.append(item.m_text);
    }
    return texts;
}

SageSalesPeriodRange todayRange()
{
    return SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(14, 32));
}

void setTodayAverageOrderValue(SageSalesTrendCard& card, SageMallSalesState state)
{
    card.setPeriodRange(todayRange());
    card.setData(SageSalesSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                 allStatuses(state));
}

const SageSalesChartLegend& legendOf(const SageSalesTrendCard& card)
{
    return *card.findChild<SageSalesChartLegend*>();
}

int titleTextWidth(const SageSalesTrendCard& card)
{
    const QLabel* titleLabel = qobject_cast<const QLabel*>(legendOf(card).parentWidget());
    return titleLabel->fontMetrics().horizontalAdvance(card.title());
}

int titleLegendGap(const SageSalesTrendCard& card)
{
    const SageSalesChartLegend& legend = legendOf(card);
    const QLabel* titleLabel = qobject_cast<const QLabel*>(legend.parentWidget());
    return legend.x() - (titleLabel->indent() + titleTextWidth(card));
}

int fullLegendRuleWidth(const SageSalesTrendCard& card)
{
    return card.frameWidth() * 2 + 16 + titleTextWidth(card) + 24 + legendOf(card).fullWidth() + 16;
}

QStringList legendToolTips(const SageSalesChartLegend& legend)
{
    QStringList toolTips;
    for (int x = 0; x < legend.width(); ++x) {
        const QString toolTip = legend.toolTipAt(QPoint(x, legend.height() / 2));
        if (!toolTip.isEmpty() && (toolTips.isEmpty() || toolTips.last() != toolTip)) {
            toolTips.append(toolTip);
        }
    }
    return toolTips;
}

int firstToolTipItemWidth(const SageSalesChartLegend& legend)
{
    int width = 0;
    while (width < legend.width() && !legend.toolTipAt(QPoint(width, legend.height() / 2)).isEmpty()) {
        ++width;
    }
    return width;
}

bool sendToolTipEvent(SageSalesChartLegend& legend, const QPoint& position)
{
    QHelpEvent event(QEvent::ToolTip, position, legend.mapToGlobal(position));
    QCoreApplication::sendEvent(&legend, &event);
    return event.isAccepted();
}

}

class SageSalesTrendCardTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void titleFollowsBinUnitAndMetric();
    void legendShowsNormalMallsInSeriesColors();
    void legendMarksMallsWithoutData();
    void legendNamesRocketGrowthError();
    void legendMarksRefreshingMalls();
    void legendKeepsStateTextWhenFullLegendFits();
    void legendDropsStateTextWhenFullLegendDoesNotFit();
    void compactLegendShowsStateInToolTipAndAccessibleName();
    void compactLegendDropsRefreshingText();
    void legendTurnsCompactOnlyWhenRuleWidthExceedsCard();
    void legendModeFollowsStateChange();
    void legendToolTipEventShowsOnlyCompactStateItems();
    void chartFillsCardBody();
    void cardKeepsMinimumHeight();
};

void SageSalesTrendCardTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

void SageSalesTrendCardTest::titleFollowsBinUnitAndMetric()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designRecentSales(30), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    QCOMPARE(card.title(), QStringLiteral("일별 총매출"));

    card.setPeriodRange(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(14, 32)));
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designTodaySales(14, 32), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    QCOMPARE(card.title(), QStringLiteral("시간대별 총매출"));

    card.setPeriodRange(monthRange());
    card.setData(SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designRecentSales(30),
                                  SageSalesPeriodRange()),
                 allStatuses(SageMallSalesState::Normal));
    QCOMPARE(card.title(), QStringLiteral("일별 구매전환율"));
}

void SageSalesTrendCardTest::legendShowsNormalMallsInSeriesColors()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designRecentSales(30), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    const QList<SageSalesLegendItem>& items = card.legendItems();

    QCOMPARE(legendTexts(card), QStringList({QStringLiteral("스마트스토어"), QStringLiteral("쿠팡 윙"),
                                             QStringLiteral("CAFE24"), QStringLiteral("마켓컬리")}));
    QCOMPARE(items.at(0).m_lineColor, QColor(47, 42, 36));
    QCOMPARE(items.at(1).m_lineColor, QColor(154, 107, 63));
    QCOMPARE(items.at(2).m_lineColor, QColor(122, 112, 100));
    QCOMPARE(items.at(3).m_lineColor, QColor(95, 127, 95));
    QCOMPARE(items.at(3).m_markerColor, QColor(95, 127, 95));
    QCOMPARE(items.at(3).m_textColor, QColor(47, 42, 36));
}

void SageSalesTrendCardTest::legendNamesRocketGrowthError()
{
    QList<SageMallSalesStatusDto> statuses = statusesOf(SageMallSalesState::Normal, SageMallSalesState::Error,
                                                        SageMallSalesState::Error, SageMallSalesState::Normal);
    statuses[1].m_errorKind = SageMallErrorKind::RocketGrowth;
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                  designRecentSales(30, {SageMall::Naver, SageMall::Kurly}), SageSalesPeriodRange()),
                 statuses);

    QCOMPARE(legendTexts(card),
             QStringList({QStringLiteral("스마트스토어"), QStringLiteral("쿠팡 윙 · 로켓그로스 오류"),
                          QStringLiteral("CAFE24 · 연동 오류"), QStringLiteral("마켓컬리")}));
    QCOMPARE(card.legendItems().at(1).m_lineColor, card.legendItems().at(2).m_lineColor);
    QCOMPARE(card.legendItems().at(1).m_textColor, card.legendItems().at(2).m_textColor);
}

void SageSalesTrendCardTest::legendMarksMallsWithoutData()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                  designRecentSales(30, {SageMall::Naver, SageMall::Kurly}), SageSalesPeriodRange()),
                 statusesOf(SageMallSalesState::Normal, SageMallSalesState::Unlinked, SageMallSalesState::Error,
                            SageMallSalesState::Normal));
    const QList<SageSalesLegendItem>& items = card.legendItems();

    QCOMPARE(legendTexts(card), QStringList({QStringLiteral("스마트스토어"), QStringLiteral("쿠팡 윙 · 미연동"),
                                             QStringLiteral("CAFE24 · 연동 오류"), QStringLiteral("마켓컬리")}));
    QCOMPARE(items.at(1).m_lineColor, QColor(220, 214, 205));
    QCOMPARE(items.at(1).m_markerColor, QColor(180, 171, 160));
    QCOMPARE(items.at(1).m_textColor, QColor(122, 112, 100));
    QCOMPARE(items.at(2).m_lineColor, QColor(220, 214, 205));
    QCOMPARE(items.at(2).m_textColor, QColor(122, 112, 100));

    SageSalesTrendCard emptyRangeCard;
    emptyRangeCard.setPeriodRange(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(0, 0)));
    emptyRangeCard.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                           statusesOf(SageMallSalesState::EmptyRange, SageMallSalesState::Unlinked,
                                      SageMallSalesState::EmptyRange, SageMallSalesState::EmptyRange));
    QCOMPARE(legendTexts(emptyRangeCard),
             QStringList({QStringLiteral("스마트스토어 · 범위 없음"), QStringLiteral("쿠팡 윙 · 미연동"),
                          QStringLiteral("CAFE24 · 범위 없음"), QStringLiteral("마켓컬리 · 범위 없음")}));
    QCOMPARE(emptyRangeCard.legendItems().at(0).m_lineColor, QColor(220, 214, 205));
    QCOMPARE(emptyRangeCard.legendItems().at(0).m_markerColor, QColor(180, 171, 160));

    SageSalesTrendCard loadingCard;
    loadingCard.setPeriodRange(monthRange());
    loadingCard.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                        allStatuses(SageMallSalesState::Loading));
    QCOMPARE(legendTexts(loadingCard),
             QStringList({QStringLiteral("스마트스토어 · 불러오는 중"), QStringLiteral("쿠팡 윙 · 불러오는 중"),
                          QStringLiteral("CAFE24 · 불러오는 중"), QStringLiteral("마켓컬리 · 불러오는 중")}));
}

void SageSalesTrendCardTest::legendMarksRefreshingMalls()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designRecentSales(30), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Refreshing,
                   SageMallSalesState::Refreshing));
    const QList<SageSalesLegendItem>& items = card.legendItems();

    QCOMPARE(items.at(2).m_text, QStringLiteral("CAFE24 · 갱신 중"));
    QCOMPARE(items.at(2).m_lineColor, QColor(201, 191, 177));
    QCOMPARE(items.at(2).m_markerColor, QColor(201, 191, 177));
    QCOMPARE(items.at(2).m_textColor, QColor(122, 112, 100));
    QCOMPARE(items.at(3).m_text, QStringLiteral("마켓컬리 · 갱신 중"));
}

void SageSalesTrendCardTest::legendKeepsStateTextWhenFullLegendFits()
{
    SageSalesTrendCard loadingCard;
    setTodayAverageOrderValue(loadingCard, SageMallSalesState::Loading);
    loadingCard.resize(833, 312);
    loadingCard.show();
    QVERIFY(QTest::qWaitForWindowExposed(&loadingCard));
    const SageSalesChartLegend& loadingLegend = legendOf(loadingCard);

    QCOMPARE(loadingCard.title(), QStringLiteral("시간대별 상품결제단가"));
    QCOMPARE(loadingLegend.isCompact(), false);
    QCOMPARE(loadingLegend.texts(),
             QStringList({QStringLiteral("스마트스토어 · 불러오는 중"), QStringLiteral("쿠팡 윙 · 불러오는 중"),
                          QStringLiteral("CAFE24 · 불러오는 중"), QStringLiteral("마켓컬리 · 불러오는 중")}));
    QTRY_COMPARE(loadingLegend.width(), loadingLegend.sizeHint().width());
    QVERIFY2(titleLegendGap(loadingCard) >= 24, qPrintable(QString::number(titleLegendGap(loadingCard))));

    SageSalesTrendCard errorCard;
    setTodayAverageOrderValue(errorCard, SageMallSalesState::Error);
    errorCard.resize(833, 312);
    errorCard.show();
    QVERIFY(QTest::qWaitForWindowExposed(&errorCard));
    const SageSalesChartLegend& errorLegend = legendOf(errorCard);

    QCOMPARE(errorLegend.isCompact(), false);
    QCOMPARE(errorLegend.texts(),
             QStringList({QStringLiteral("스마트스토어 · 연동 오류"), QStringLiteral("쿠팡 윙 · 연동 오류"),
                          QStringLiteral("CAFE24 · 연동 오류"), QStringLiteral("마켓컬리 · 연동 오류")}));
    QTRY_COMPARE(errorLegend.width(), errorLegend.sizeHint().width());
    QVERIFY2(titleLegendGap(errorCard) >= 24, qPrintable(QString::number(titleLegendGap(errorCard))));
}

void SageSalesTrendCardTest::legendDropsStateTextWhenFullLegendDoesNotFit()
{
    const QStringList names({QStringLiteral("스마트스토어"), QStringLiteral("쿠팡 윙"), QStringLiteral("CAFE24"),
                             QStringLiteral("마켓컬리")});
    for (const SageMallSalesState state : {SageMallSalesState::Loading, SageMallSalesState::Error}) {
        SageSalesTrendCard card;
        setTodayAverageOrderValue(card, state);
        card.resize(622, 312);
        card.show();
        QVERIFY(QTest::qWaitForWindowExposed(&card));
        const SageSalesChartLegend& legend = legendOf(card);

        QCOMPARE(legend.isCompact(), true);
        QCOMPARE(legend.texts(), names);
        QTRY_COMPARE(legend.width(), legend.sizeHint().width());
        QVERIFY2(titleLegendGap(card) >= 24, qPrintable(QString::number(titleLegendGap(card))));
    }
}

void SageSalesTrendCardTest::compactLegendShowsStateInToolTipAndAccessibleName()
{
    SageSalesTrendCard compactCard;
    setTodayAverageOrderValue(compactCard, SageMallSalesState::Loading);
    compactCard.resize(622, 312);
    compactCard.show();
    QVERIFY(QTest::qWaitForWindowExposed(&compactCard));
    const SageSalesChartLegend& compactLegend = legendOf(compactCard);
    QTRY_COMPARE(compactLegend.width(), compactLegend.sizeHint().width());

    const QStringList fullTexts({QStringLiteral("스마트스토어 · 불러오는 중"), QStringLiteral("쿠팡 윙 · 불러오는 중"),
                                 QStringLiteral("CAFE24 · 불러오는 중"), QStringLiteral("마켓컬리 · 불러오는 중")});
    QCOMPARE(compactLegend.isCompact(), true);
    QCOMPARE(legendToolTips(compactLegend), fullTexts);
    QCOMPARE(compactLegend.accessibleName(), fullTexts.join(QStringLiteral(", ")));

    SageSalesTrendCard fullCard;
    setTodayAverageOrderValue(fullCard, SageMallSalesState::Loading);
    fullCard.resize(833, 312);
    fullCard.show();
    QVERIFY(QTest::qWaitForWindowExposed(&fullCard));
    const SageSalesChartLegend& fullLegend = legendOf(fullCard);
    QTRY_COMPARE(fullLegend.width(), fullLegend.sizeHint().width());

    QCOMPARE(fullLegend.isCompact(), false);
    QCOMPARE(legendToolTips(fullLegend), QStringList());
    QCOMPARE(fullLegend.accessibleName(), fullTexts.join(QStringLiteral(", ")));
}

void SageSalesTrendCardTest::compactLegendDropsRefreshingText()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designRecentSales(30), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Refreshing,
                   SageMallSalesState::Refreshing));
    card.resize(833, 312);
    card.show();
    QVERIFY(QTest::qWaitForWindowExposed(&card));
    const SageSalesChartLegend& legend = legendOf(card);
    QCOMPARE(legend.isCompact(), false);

    card.resize(fullLegendRuleWidth(card) - 1, 312);
    QTRY_COMPARE(legend.width(), legend.sizeHint().width());

    QCOMPARE(legend.isCompact(), true);
    QCOMPARE(legend.texts(), QStringList({QStringLiteral("스마트스토어"), QStringLiteral("쿠팡 윙"),
                                          QStringLiteral("CAFE24"), QStringLiteral("마켓컬리")}));
    QCOMPARE(legendToolTips(legend),
             QStringList({QStringLiteral("CAFE24 · 갱신 중"), QStringLiteral("마켓컬리 · 갱신 중")}));
}

void SageSalesTrendCardTest::legendTurnsCompactOnlyWhenRuleWidthExceedsCard()
{
    SageSalesTrendCard card;
    setTodayAverageOrderValue(card, SageMallSalesState::Loading);
    card.resize(833, 312);
    card.show();
    QVERIFY(QTest::qWaitForWindowExposed(&card));
    const SageSalesChartLegend& legend = legendOf(card);
    QCOMPARE(legend.isCompact(), false);
    QCOMPARE(legend.fullWidth(), legend.sizeHint().width());
    const int ruleWidth = fullLegendRuleWidth(card);

    card.resize(ruleWidth, 312);
    QTRY_COMPARE(legend.width(), legend.sizeHint().width());
    QCOMPARE(legend.isCompact(), false);
    QTRY_COMPARE(titleLegendGap(card), 24);

    card.resize(ruleWidth - 1, 312);
    QTRY_COMPARE(legend.width(), legend.sizeHint().width());
    QCOMPARE(legend.isCompact(), true);
    QVERIFY2(titleLegendGap(card) >= 24, qPrintable(QString::number(titleLegendGap(card))));
}

void SageSalesTrendCardTest::legendModeFollowsStateChange()
{
    SageSalesTrendCard card;
    card.setPeriodRange(todayRange());
    card.setData(SageSalesSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{}, designTodaySales(14, 32),
                                  SageSalesPeriodRange()),
                 allStatuses(SageMallSalesState::Normal));
    card.resize(622, 312);
    card.show();
    QVERIFY(QTest::qWaitForWindowExposed(&card));
    const SageSalesChartLegend& legend = legendOf(card);
    QCOMPARE(legend.isCompact(), false);

    card.setData(SageSalesSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                 allStatuses(SageMallSalesState::Loading));
    QCOMPARE(legend.isCompact(), true);

    card.setData(SageSalesSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{}, designTodaySales(14, 32),
                                  SageSalesPeriodRange()),
                 allStatuses(SageMallSalesState::Normal));
    QCOMPARE(legend.isCompact(), false);
    QTRY_COMPARE(legend.width(), legend.sizeHint().width());
    QVERIFY2(titleLegendGap(card) >= 24, qPrintable(QString::number(titleLegendGap(card))));
}

void SageSalesTrendCardTest::legendToolTipEventShowsOnlyCompactStateItems()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                  designRecentSales(30, {SageMall::Coupang, SageMall::Cafe24, SageMall::Kurly}),
                                  SageSalesPeriodRange()),
                 statusesOf(SageMallSalesState::Loading, SageMallSalesState::Normal, SageMallSalesState::Normal,
                            SageMallSalesState::Normal));
    card.resize(833, 312);
    card.show();
    QVERIFY(QTest::qWaitForWindowExposed(&card));
    SageSalesChartLegend* legend = card.findChild<SageSalesChartLegend*>();
    QTRY_COMPARE(legend->width(), legend->sizeHint().width());
    QCOMPARE(legend->isCompact(), false);
    QCOMPARE(sendToolTipEvent(*legend, QPoint(12, legend->height() / 2)), false);

    card.resize(fullLegendRuleWidth(card) - 1, 312);
    QTRY_COMPARE(legend->width(), legend->sizeHint().width());
    QCOMPARE(legend->isCompact(), true);
    const int stateItemWidth = firstToolTipItemWidth(*legend);
    QVERIFY(stateItemWidth > 0);
    const int centerY = legend->height() / 2;

    QCOMPARE(sendToolTipEvent(*legend, QPoint(stateItemWidth / 2, centerY)), true);
    QTRY_COMPARE(QToolTip::text(), QStringLiteral("스마트스토어 · 불러오는 중"));
    QCOMPARE(sendToolTipEvent(*legend, QPoint(stateItemWidth + 8, centerY)), false);
    QCOMPARE(sendToolTipEvent(*legend, QPoint(stateItemWidth + 16 + 12, centerY)), false);
}

void SageSalesTrendCardTest::chartFillsCardBody()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designRecentSales(30), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    card.resize(833, 312);
    card.show();
    QVERIFY(QTest::qWaitForWindowExposed(&card));

    QCOMPARE(card.chart().geometry(), card.bodyRect());
    QCOMPARE(card.chart().size(), QSize(831, 272));
}

void SageSalesTrendCardTest::cardKeepsMinimumHeight()
{
    SageSalesTrendCard card;
    QCOMPARE(card.minimumHeight(), 160);
}

QTEST_MAIN(SageSalesTrendCardTest)

#include "SageSalesTrendCardTest.moc"
