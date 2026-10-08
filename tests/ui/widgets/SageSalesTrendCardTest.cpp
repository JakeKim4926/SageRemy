#include "ui/widgets/SageSalesTrendCard.h"

#include "SageTestDashboardSales.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageSalesChartLegend.h"
#include "ui/widgets/SageSalesTrendChart.h"

#include <QApplication>
#include <QColor>
#include <QDate>
#include <QList>
#include <QObject>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>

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

}

class SageSalesTrendCardTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void titleFollowsBinUnitAndMetric();
    void legendShowsNormalMallsInSeriesColors();
    void legendMarksMallsWithoutData();
    void legendMarksRefreshingMalls();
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
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, designRecentSales(30)),
                 allStatuses(SageMallSalesState::Normal));
    QCOMPARE(card.title(), QStringLiteral("일별 총매출"));

    card.setPeriodRange(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(14, 32)));
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, designTodaySales(14, 32)),
                 allStatuses(SageMallSalesState::Normal));
    QCOMPARE(card.title(), QStringLiteral("시간대별 총매출"));

    card.setPeriodRange(monthRange());
    card.setData(SageSalesSummary(SageSalesMetric::ConversionRate, designRecentSales(30)),
                 allStatuses(SageMallSalesState::Normal));
    QCOMPARE(card.title(), QStringLiteral("일별 구매전환율"));
}

void SageSalesTrendCardTest::legendShowsNormalMallsInSeriesColors()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, designRecentSales(30)),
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

void SageSalesTrendCardTest::legendMarksMallsWithoutData()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, designRecentSales(30, {SageMall::Naver, SageMall::Kurly})),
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
    emptyRangeCard.setData(SageSalesSummary(SageSalesMetric::Revenue, {}),
                           statusesOf(SageMallSalesState::EmptyRange, SageMallSalesState::Unlinked,
                                      SageMallSalesState::EmptyRange, SageMallSalesState::EmptyRange));
    QCOMPARE(legendTexts(emptyRangeCard),
             QStringList({QStringLiteral("스마트스토어 · 범위 없음"), QStringLiteral("쿠팡 윙 · 미연동"),
                          QStringLiteral("CAFE24 · 범위 없음"), QStringLiteral("마켓컬리 · 범위 없음")}));
    QCOMPARE(emptyRangeCard.legendItems().at(0).m_lineColor, QColor(220, 214, 205));
    QCOMPARE(emptyRangeCard.legendItems().at(0).m_markerColor, QColor(180, 171, 160));

    SageSalesTrendCard loadingCard;
    loadingCard.setPeriodRange(monthRange());
    loadingCard.setData(SageSalesSummary(SageSalesMetric::Revenue, {}), allStatuses(SageMallSalesState::Loading));
    QCOMPARE(legendTexts(loadingCard),
             QStringList({QStringLiteral("스마트스토어 · 불러오는 중"), QStringLiteral("쿠팡 윙 · 불러오는 중"),
                          QStringLiteral("CAFE24 · 불러오는 중"), QStringLiteral("마켓컬리 · 불러오는 중")}));
}

void SageSalesTrendCardTest::legendMarksRefreshingMalls()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, designRecentSales(30)),
                 statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Refreshing,
                            SageMallSalesState::Refreshing));
    const QList<SageSalesLegendItem>& items = card.legendItems();

    QCOMPARE(items.at(2).m_text, QStringLiteral("CAFE24 · 갱신 중"));
    QCOMPARE(items.at(2).m_lineColor, QColor(201, 191, 177));
    QCOMPARE(items.at(2).m_markerColor, QColor(201, 191, 177));
    QCOMPARE(items.at(2).m_textColor, QColor(122, 112, 100));
    QCOMPARE(items.at(3).m_text, QStringLiteral("마켓컬리 · 갱신 중"));
}

void SageSalesTrendCardTest::chartFillsCardBody()
{
    SageSalesTrendCard card;
    card.setPeriodRange(monthRange());
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, designRecentSales(30)),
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
