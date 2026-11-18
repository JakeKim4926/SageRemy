#include "ui/widgets/SageMallCompareCard.h"

#include "SageTestDashboardSales.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageLabel.h"

#include <QApplication>
#include <QColor>
#include <QDate>
#include <QFontMetrics>
#include <QImage>
#include <QList>
#include <QObject>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>
#include <QtMath>

using SageTestDashboardSales::allStatuses;
using SageTestDashboardSales::designMonthSales;
using SageTestDashboardSales::statusesOf;

namespace {

bool columnHasColor(const QImage& image, int x, const QColor& color)
{
    for (int y = 0; y < image.height(); ++y) {
        if (image.pixelColor(x, y) == color) {
            return true;
        }
    }
    return false;
}

bool regionHasColor(const QImage& image, const QRect& region, const QColor& color)
{
    for (int x = region.left(); x <= region.right(); ++x) {
        for (int y = region.top(); y <= region.bottom(); ++y) {
            if (image.pixelColor(x, y) == color) {
                return true;
            }
        }
    }
    return false;
}

QList<SageMallSalesDto> scaledRevenueSales(double factor)
{
    QList<SageMallSalesDto> sales = designMonthSales();
    for (SageMallSalesDto& mallSales : sales) {
        for (SageSalesBinDto& bin : mallSales.m_currentBins) {
            bin.m_paidProductAmount *= factor;
        }
    }
    return sales;
}

}

class SageMallCompareCardTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void designMonthRevenueMatchesDesign();
    void conversionShowsReferenceAndNotProvidedMall();
    void periodTextShowsMetricUnit();
    void refreshingBarsAreDimmed();
    void firstLoadShowsDashAndStatus();
    void noNormalMallShowsStatusForEveryMall();
    void rocketGrowthErrorRowNamesErrorKind();
    void emptyRangeShowsRangeStatus();
    void emptyRangeStatusFollowsRangeTime();
    void drawsHeaderBarsAndTrack();
    void drawsReferenceLine();
    void compactLayoutStartsBelowDesignThreshold();
    void normalLayoutReferenceRowIsSixteenHigh();
    void minimumWindowRevenueFitsInCompactRows();
    void minimumWindowConversionFitsInCompactRows();
    void compactValueColumnWidensForLongValue();
    void compactBarsHideBelowMinimumWidth();
    void compactBarsHiddenForTrillionValues();
    void normalLayoutKeepsEightGapAndCentersRows();
    void normalLayoutHasNoSpareAtThreshold();
    void compactLayoutKeepsFourGapAndFourPadding();
    void compactLayoutCentersRowsWithoutReference();
    void compactHiddenBarsHideReferenceLegend();
    void oddSpareHeightGoesToTop();

private:
    static QImage render(SageMallCompareCard& card, int height = 311);
    static void verifyItemsFitInBody(const SageMallCompareCard& card, int expectedItemCount);
    static void verifyGaps(const QList<QRect>& rects, int gap);
    static void verifyCentered(const SageMallCompareCard& card);
};

void SageMallCompareCardTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

QImage SageMallCompareCardTest::render(SageMallCompareCard& card, int height)
{
    card.resize(card.sizeHint().width(), height);
    card.show();
    if (!QTest::qWaitForWindowExposed(&card)) {
        return {};
    }
    return card.grab().toImage();
}

void SageMallCompareCardTest::designMonthRevenueMatchesDesign()
{
    SageMallCompareCard card;
    card.setPeriod(SageSalesPeriod::RecentMonth);
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    const QList<SageMallCompareRow>& rows = card.rows();

    QCOMPARE(card.sizeHint().width(), 322);
    QCOMPARE(card.periodText(), QStringLiteral("최근 30일 · 합계 · 단위 원"));
    const QList<SageLabel*> labels = card.findChildren<SageLabel*>();
    QStringList labelTexts;
    for (const SageLabel* label : labels) {
        labelTexts.append(label->text());
    }
    QCOMPARE(labelTexts, QStringList({QStringLiteral("쇼핑몰 비교"), QStringLiteral("최근 30일 · 합계 · 단위 원")}));
    QCOMPARE(card.hasReference(), false);
    QCOMPARE(rows.size(), 4);
    QCOMPARE(rows.at(0).m_name, QStringLiteral("스마트스토어"));
    QCOMPARE(rows.at(0).m_value, QStringLiteral("626,226,402"));
    QCOMPARE(rows.at(0).m_valueColor, QColor(47, 42, 36));
    QCOMPARE(rows.at(0).m_barRatio, 1.0);
    QCOMPARE(rows.at(0).m_barColor, QColor(47, 42, 36));
    QCOMPARE(rows.at(1).m_name, QStringLiteral("쿠팡 윙"));
    QCOMPARE(rows.at(1).m_value, QStringLiteral("378,422,560"));
    QCOMPARE(QString::number(rows.at(1).m_barRatio * 100.0, 'f', 1), QStringLiteral("60.4"));
    QCOMPARE(rows.at(1).m_barColor, QColor(154, 107, 63));
    QCOMPARE(rows.at(2).m_value, QStringLiteral("90,918,572"));
    QCOMPARE(QString::number(rows.at(2).m_barRatio * 100.0, 'f', 1), QStringLiteral("14.5"));
    QCOMPARE(rows.at(2).m_markerColor, QColor(122, 112, 100));
    QCOMPARE(rows.at(3).m_value, QStringLiteral("56,178,044"));
    QCOMPARE(QString::number(rows.at(3).m_barRatio * 100.0, 'f', 1), QStringLiteral("9.0"));
    QCOMPARE(rows.at(3).m_barColor, QColor(95, 127, 95));
}

void SageMallCompareCardTest::conversionShowsReferenceAndNotProvidedMall()
{
    SageMallCompareCard card;
    card.setPeriod(SageSalesPeriod::RecentMonth);
    card.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    const QList<SageMallCompareRow>& rows = card.rows();

    QCOMPARE(card.periodText(), QStringLiteral("최근 30일 · 기간 평균 · 단위 %"));
    QCOMPARE(rows.at(0).m_name, QStringLiteral("쿠팡 윙"));
    QCOMPARE(rows.at(0).m_value, QStringLiteral("4.09"));
    QCOMPARE(rows.at(1).m_name, QStringLiteral("스마트스토어"));
    QCOMPARE(QString::number(rows.at(1).m_barRatio * 100.0, 'f', 1), QStringLiteral("69.8"));
    QCOMPARE(rows.at(2).m_value, QStringLiteral("1.78"));
    QCOMPARE(rows.at(3).m_name, QStringLiteral("마켓컬리"));
    QCOMPARE(rows.at(3).m_value, QStringLiteral("—"));
    QCOMPARE(rows.at(3).m_valueColor, QColor(122, 112, 100));
    QCOMPARE(rows.at(3).m_markerColor, QColor(180, 171, 160));
    QCOMPARE(rows.at(3).m_hasBar, false);
    QCOMPARE(rows.at(3).m_status, QStringLiteral("미제공 · API에 해당 지표 없음"));
    QCOMPARE(card.hasReference(), true);
    QCOMPARE(QString::number(card.referenceRatio() * 100.0, 'f', 1), QStringLiteral("77.7"));
    QCOMPARE(card.referenceText(), QStringLiteral("세로선 = 전체 3.18%"));
}

void SageMallCompareCardTest::periodTextShowsMetricUnit()
{
    SageMallCompareCard visitorsCard;
    visitorsCard.setPeriod(SageSalesPeriod::RecentWeek);
    visitorsCard.setData(
        SageSalesSummary(SageSalesMetric::Visitors, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    QCOMPARE(visitorsCard.periodText(), QStringLiteral("최근 7일 · 합계 · 단위 명"));
    for (const SageMallCompareRow& row : visitorsCard.rows()) {
        QVERIFY2(!row.m_value.endsWith(QStringLiteral("명")), qPrintable(row.m_value));
    }

    SageMallCompareCard averageCard;
    averageCard.setPeriod(SageSalesPeriod::RecentWeek);
    averageCard.setData(SageSalesSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{}, designMonthSales(),
                                         SageSalesPeriodRange()),
                        allStatuses(SageMallSalesState::Normal));
    QCOMPARE(averageCard.periodText(), QStringLiteral("최근 7일 · 기간 평균 · 단위 원"));
    for (const SageMallCompareRow& row : averageCard.rows()) {
        QVERIFY2(!row.m_value.endsWith(QStringLiteral("원")), qPrintable(row.m_value));
    }
    QVERIFY2(averageCard.referenceText().endsWith(QStringLiteral(" 원")), qPrintable(averageCard.referenceText()));
}

void SageMallCompareCardTest::refreshingBarsAreDimmed()
{
    SageMallCompareCard card;
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Refreshing,
                   SageMallSalesState::Refreshing));
    const QList<SageMallCompareRow>& rows = card.rows();

    QCOMPARE(rows.at(0).m_barColor, QColor(47, 42, 36));
    QCOMPARE(rows.at(2).m_name, QStringLiteral("CAFE24"));
    QCOMPARE(rows.at(2).m_value, QStringLiteral("90,918,572"));
    QCOMPARE(rows.at(2).m_valueColor, QColor(122, 112, 100));
    QCOMPARE(rows.at(2).m_markerColor, QColor(201, 191, 177));
    QCOMPARE(rows.at(2).m_barColor, QColor(220, 214, 205));
    QCOMPARE(rows.at(3).m_barColor, QColor(220, 214, 205));
}

void SageMallCompareCardTest::firstLoadShowsDashAndStatus()
{
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                 allStatuses(SageMallSalesState::Loading));
    const QList<SageMallCompareRow>& rows = card.rows();

    QCOMPARE(rows.size(), 4);
    for (const SageMallCompareRow& row : rows) {
        QCOMPARE(row.m_value, QStringLiteral("—"));
        QCOMPARE(row.m_hasBar, false);
        QCOMPARE(row.m_status, QStringLiteral("불러오는 중 · 요청 중"));
    }
    QCOMPARE(rows.at(0).m_name, QStringLiteral("스마트스토어"));
    QCOMPARE(rows.at(3).m_name, QStringLiteral("마켓컬리"));
}

void SageMallCompareCardTest::noNormalMallShowsStatusForEveryMall()
{
    const QString cause = QStringLiteral("네트워크 연결 실패");
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                 allStatuses(SageMallSalesState::Error, cause));

    for (const SageMallCompareRow& row : card.rows()) {
        QCOMPARE(row.m_status, QStringLiteral("연동 오류 · 네트워크 연결 실패"));
        QCOMPARE(row.m_markerColor, QColor(180, 171, 160));
    }
    QCOMPARE(card.hasReference(), false);
}

void SageMallCompareCardTest::rocketGrowthErrorRowNamesErrorKind()
{
    QList<SageMallSalesStatusDto> statuses =
        allStatuses(SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    statuses[1].m_errorKind = SageMallErrorKind::RocketGrowth;
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()), statuses);

    QCOMPARE(card.rows().at(0).m_status, QStringLiteral("연동 오류 · 인증 만료 (HTTP 401)"));
    QCOMPARE(card.rows().at(1).m_status, QStringLiteral("로켓그로스 오류 · 인증 만료 (HTTP 401)"));
}

void SageMallCompareCardTest::emptyRangeShowsRangeStatus()
{
    SageMallCompareCard card;
    card.setPeriodRange(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(0, 0)));
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                 allStatuses(SageMallSalesState::EmptyRange));

    for (const SageMallCompareRow& row : card.rows()) {
        QCOMPARE(row.m_value, QStringLiteral("—"));
        QCOMPARE(row.m_hasBar, false);
        QCOMPARE(row.m_status, QStringLiteral("범위 없음 · 00:00 ~ 00:00 · 요청 안 함"));
        QCOMPARE(row.m_markerColor, QColor(180, 171, 160));
    }
    QCOMPARE(card.hasReference(), false);
}

void SageMallCompareCardTest::emptyRangeStatusFollowsRangeTime()
{
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                 allStatuses(SageMallSalesState::EmptyRange));
    card.setPeriodRange(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(14, 0), QTime(14, 0)));

    QCOMPARE(card.rows().size(), 4);
    for (const SageMallCompareRow& row : card.rows()) {
        QCOMPARE(row.m_status, QStringLiteral("범위 없음 · 14:00 ~ 14:00 · 요청 안 함"));
    }
}

void SageMallCompareCardTest::drawsHeaderBarsAndTrack()
{
    SageMallCompareCard card;
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    const QImage image = render(card);

    QCOMPARE(image.width(), 322);
    QCOMPARE(image.pixelColor(0, 100), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(321, 100), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(16, 122), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(17, 122), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(304, 122), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(305, 122), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(2, 20), QColor(242, 238, 231));
    QCOMPARE(image.pixelColor(2, 38), QColor(220, 214, 205));
    QVERIFY(columnHasColor(image, 17 + 270, QColor(47, 42, 36)));
    QVERIFY(columnHasColor(image, 17 + 10, QColor(154, 107, 63)));
    QVERIFY(columnHasColor(image, 17 + 270, QColor(242, 238, 231)));
    QVERIFY(!columnHasColor(image, 17 + 270, QColor(154, 107, 63)));
}

void SageMallCompareCardTest::drawsReferenceLine()
{
    SageMallCompareCard card;
    card.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    const QImage image = render(card);
    const int referenceX = 17 + qRound(288 * card.referenceRatio());

    QVERIFY(columnHasColor(image, referenceX, QColor(47, 42, 36)));
    QVERIFY(columnHasColor(image, 17, QColor(47, 42, 36)));
}

void SageMallCompareCardTest::verifyItemsFitInBody(const SageMallCompareCard& card, int expectedItemCount)
{
    const QList<QRect> rects = card.itemRects();
    const QRect body = card.bodyRect();
    QCOMPARE(rects.size(), expectedItemCount);
    QVERIFY2(rects.first().top() >= body.top() + 4, qPrintable(QString::number(rects.first().top())));
    QVERIFY2(rects.last().bottom() <= body.bottom() - 4, qPrintable(QString::number(rects.last().bottom())));
    verifyGaps(rects, 4);
    for (const QRect& rect : rects) {
        QCOMPARE(rect.left(), 17);
        QCOMPARE(rect.width(), 288);
    }
}

void SageMallCompareCardTest::verifyGaps(const QList<QRect>& rects, int gap)
{
    for (int index = 1; index < rects.size(); ++index) {
        QCOMPARE(rects.at(index).top() - rects.at(index - 1).bottom() - 1, gap);
    }
}

void SageMallCompareCardTest::verifyCentered(const SageMallCompareCard& card)
{
    const QList<QRect> rects = card.itemRects();
    const QRect body = card.bodyRect();
    const int topSpace = rects.first().top() - body.top();
    const int bottomSpace = body.bottom() - rects.last().bottom();
    QVERIFY2(topSpace - bottomSpace == (topSpace + bottomSpace) % 2,
             qPrintable(QStringLiteral("%1 / %2").arg(topSpace).arg(bottomSpace)));
}

void SageMallCompareCardTest::compactLayoutStartsBelowDesignThreshold()
{
    SageMallCompareCard revenueCard;
    revenueCard.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    render(revenueCard, 1 + 38 + 12 + 4 * 34 + 3 * 8 + 12 + 1);
    QCOMPARE(revenueCard.bodyRect().height() - 24, 160);
    QCOMPARE(revenueCard.isCompactLayout(), false);
    revenueCard.resize(revenueCard.width(), revenueCard.height() - 1);
    QTRY_COMPARE(revenueCard.bodyRect().height() - 24, 159);
    QCOMPARE(revenueCard.isCompactLayout(), true);

    SageMallCompareCard conversionCard;
    conversionCard.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    render(conversionCard, 1 + 38 + 12 + 4 * 34 + 3 * 8 + 8 + 16 + 12 + 1);
    QCOMPARE(conversionCard.bodyRect().height() - 24, 184);
    QCOMPARE(conversionCard.isCompactLayout(), false);
    conversionCard.resize(conversionCard.width(), conversionCard.height() - 1);
    QTRY_COMPARE(conversionCard.bodyRect().height() - 24, 183);
    QCOMPARE(conversionCard.isCompactLayout(), true);
}

void SageMallCompareCardTest::normalLayoutReferenceRowIsSixteenHigh()
{
    SageMallCompareCard card;
    card.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    render(card);

    QCOMPARE(card.isCompactLayout(), false);
    const QList<QRect> rects = card.itemRects();
    QCOMPARE(rects.size(), 5);
    QCOMPARE(rects.last().height(), 16);
}

void SageMallCompareCardTest::minimumWindowRevenueFitsInCompactRows()
{
    SageMallCompareCard card;
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    const QImage image = render(card, 160);

    QCOMPARE(card.bodyRect().height(), 120);
    QCOMPARE(card.isCompactLayout(), true);
    verifyItemsFitInBody(card, 4);
    const QList<QRect> rects = card.itemRects();
    for (const QRect& rect : rects) {
        QCOMPARE(rect.height(), 20);
    }
    QCOMPARE(card.compactNameWidth(), 84);
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::ListStrong));
    int widestValue = 64;
    for (const SageMallCompareRow& row : card.rows()) {
        widestValue = qMax(widestValue, metrics.horizontalAdvance(row.m_value));
    }
    QCOMPARE(card.compactValueWidth(), widestValue);
    QCOMPARE(card.hasCompactBars(), true);
    const int barTop = rects.first().top() + 5;
    const int barRight = 17 + 288 - card.compactValueWidth() - 8 - 1;
    QCOMPARE(image.pixelColor(128, barTop + 5), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(129, barTop), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(129, barTop + 9), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(129, barTop - 1), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(barRight, barTop + 5), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(barRight + 1, barTop + 5), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(barRight, rects.at(1).top() + 10), QColor(242, 238, 231));
}

void SageMallCompareCardTest::minimumWindowConversionFitsInCompactRows()
{
    SageMallCompareCard card;
    card.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    const QImage image = render(card, 160);

    QCOMPARE(card.isCompactLayout(), true);
    verifyItemsFitInBody(card, 5);
    const QList<QRect> rects = card.itemRects();
    QCOMPARE(rects.last().height(), 16);
    QCOMPARE(card.compactValueWidth(), 64);
    const int barWidth = 288 - 12 - 8 - 84 - 8 - 64 - 8;
    QCOMPARE(barWidth, 104);
    const int referenceX = 129 + qRound(barWidth * card.referenceRatio());
    QCOMPARE(image.pixelColor(referenceX, rects.at(1).top() + 5 - 3), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(referenceX, rects.at(1).top() + 5 + 10 + 2), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(referenceX, rects.at(1).top() + 5 - 4), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(17, rects.last().top() + 8), QColor(47, 42, 36));
    QVERIFY(!columnHasColor(image.copy(129, rects.at(3).top(), barWidth, 20), 0, QColor(242, 238, 231)));
}

void SageMallCompareCardTest::compactValueColumnWidensForLongValue()
{
    SageMallCompareCard card;
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, scaledRevenueSales(100.0), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    render(card, 160);
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::ListStrong));
    const int longestValue = metrics.horizontalAdvance(card.rows().first().m_value);

    QVERIFY2(longestValue > 64, qPrintable(card.rows().first().m_value));
    QCOMPARE(card.compactValueWidth(), longestValue);
}

void SageMallCompareCardTest::compactBarsHideBelowMinimumWidth()
{
    QCOMPARE(SageMallCompareCard::compactBarWidth(288, 84, 128), 40);
    QCOMPARE(SageMallCompareCard::canShowCompactBars(40), true);
    QCOMPARE(SageMallCompareCard::compactBarWidth(288, 84, 129), 39);
    QCOMPARE(SageMallCompareCard::canShowCompactBars(39), false);
}

void SageMallCompareCardTest::compactBarsHiddenForTrillionValues()
{
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, scaledRevenueSales(10000000.0),
                                  SageSalesPeriodRange()),
                 allStatuses(SageMallSalesState::Normal));
    const QImage image = render(card, 160);

    QCOMPARE(card.isCompactLayout(), true);
    QVERIFY2(card.compactValueWidth() > 128, qPrintable(QString::number(card.compactValueWidth())));
    QCOMPARE(card.hasCompactBars(), false);
    const QList<QRect> rects = card.itemRects();
    QCOMPARE(rects.size(), 4);
    for (const QRect& rect : rects) {
        QVERIFY(!regionHasColor(image, QRect(129, rect.top(), 17 + 288 - 129, rect.height()), QColor(242, 238, 231)));
    }
}

void SageMallCompareCardTest::normalLayoutKeepsEightGapAndCentersRows()
{
    SageMallCompareCard revenueCard;
    revenueCard.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    for (const int height : {311, 600}) {
        render(revenueCard, height);
        QCOMPARE(revenueCard.isCompactLayout(), false);
        QCOMPARE(revenueCard.itemRects().size(), 4);
        verifyGaps(revenueCard.itemRects(), 8);
        verifyCentered(revenueCard);
    }

    SageMallCompareCard conversionCard;
    conversionCard.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    for (const int height : {311, 600}) {
        render(conversionCard, height);
        QCOMPARE(conversionCard.isCompactLayout(), false);
        QCOMPARE(conversionCard.itemRects().size(), 5);
        verifyGaps(conversionCard.itemRects(), 8);
        verifyCentered(conversionCard);
    }
}

void SageMallCompareCardTest::normalLayoutHasNoSpareAtThreshold()
{
    SageMallCompareCard revenueCard;
    revenueCard.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    render(revenueCard, 1 + 38 + 12 + 4 * 34 + 3 * 8 + 12 + 1);
    QCOMPARE(revenueCard.isCompactLayout(), false);
    QCOMPARE(revenueCard.itemRects().constFirst().top(), revenueCard.bodyRect().top() + 12);
    QCOMPARE(revenueCard.itemRects().constLast().bottom(), revenueCard.bodyRect().bottom() - 12);

    SageMallCompareCard conversionCard;
    conversionCard.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    render(conversionCard, 1 + 38 + 12 + 4 * 34 + 3 * 8 + 8 + 16 + 12 + 1);
    QCOMPARE(conversionCard.isCompactLayout(), false);
    QCOMPARE(conversionCard.itemRects().constFirst().top(), conversionCard.bodyRect().top() + 12);
    QCOMPARE(conversionCard.itemRects().constLast().bottom(), conversionCard.bodyRect().bottom() - 12);
}

void SageMallCompareCardTest::compactLayoutKeepsFourGapAndFourPadding()
{
    SageMallCompareCard card;
    card.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    render(card, 160);
    QCOMPARE(card.bodyRect().height(), 120);
    QCOMPARE(card.isCompactLayout(), true);
    QCOMPARE(card.hasReferenceLegend(), true);
    verifyItemsFitInBody(card, 5);
    QCOMPARE(card.itemRects().constFirst().top(), card.bodyRect().top() + 4);
    QCOMPARE(card.itemRects().constLast().bottom(), card.bodyRect().bottom() - 4);

    card.resize(card.width(), 161);
    QTRY_COMPARE(card.bodyRect().height(), 121);
    QCOMPARE(card.isCompactLayout(), true);
    verifyItemsFitInBody(card, 5);
    verifyCentered(card);
}

void SageMallCompareCardTest::compactLayoutCentersRowsWithoutReference()
{
    SageMallCompareCard card;
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    render(card, 160);
    QCOMPARE(card.isCompactLayout(), true);
    verifyItemsFitInBody(card, 4);
    QCOMPARE(card.itemRects().constLast().bottom() - card.itemRects().constFirst().top() + 1, 92);
    verifyCentered(card);
}

void SageMallCompareCardTest::compactHiddenBarsHideReferenceLegend()
{
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{},
                                  scaledRevenueSales(10000000000.0), SageSalesPeriodRange()),
                 allStatuses(SageMallSalesState::Normal));
    const QImage image = render(card, 160);

    QCOMPARE(card.isCompactLayout(), true);
    QCOMPARE(card.hasReference(), true);
    QVERIFY2(card.compactValueWidth() > 128, qPrintable(QString::number(card.compactValueWidth())));
    QCOMPARE(card.hasCompactBars(), false);
    QCOMPARE(card.hasReferenceLegend(), false);
    const QList<QRect> rects = card.itemRects();
    QCOMPARE(rects.size(), 4);
    const QRect body = card.bodyRect();
    const QRect belowRows(17, rects.last().bottom() + 1, 288, body.bottom() - rects.last().bottom());
    QVERIFY(!regionHasColor(image, belowRows, QColor(47, 42, 36)));
    QVERIFY(!regionHasColor(image, belowRows, QColor(122, 112, 100)));

    render(card);
    QCOMPARE(card.isCompactLayout(), false);
    QCOMPARE(card.hasReferenceLegend(), true);
    QCOMPARE(card.itemRects().size(), 5);
}

void SageMallCompareCardTest::oddSpareHeightGoesToTop()
{
    SageMallCompareCard revenueCard;
    revenueCard.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    render(revenueCard, 161);
    QCOMPARE(revenueCard.bodyRect().height(), 121);
    QCOMPARE(revenueCard.isCompactLayout(), true);
    QCOMPARE(revenueCard.itemRects().constFirst().top(), revenueCard.bodyRect().top() + 4 + 11);
    QCOMPARE(revenueCard.itemRects().constLast().bottom(), revenueCard.bodyRect().bottom() - 4 - 10);

    SageMallCompareCard conversionCard;
    conversionCard.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    render(conversionCard, 161);
    QCOMPARE(conversionCard.bodyRect().height(), 121);
    QCOMPARE(conversionCard.isCompactLayout(), true);
    QCOMPARE(conversionCard.itemRects().constFirst().top(), conversionCard.bodyRect().top() + 4 + 1);
    QCOMPARE(conversionCard.itemRects().constLast().bottom(), conversionCard.bodyRect().bottom() - 4);
}

QTEST_MAIN(SageMallCompareCardTest)

#include "SageMallCompareCardTest.moc"
