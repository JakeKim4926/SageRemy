#include "ui/widgets/SageMallCompareCard.h"

#include "SageTestDashboardSales.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageLabel.h"

#include <QApplication>
#include <QColor>
#include <QFontMetrics>
#include <QImage>
#include <QList>
#include <QObject>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QTest>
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

}

class SageMallCompareCardTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void designMonthRevenueMatchesDesign();
    void conversionShowsReferenceAndNotProvidedMall();
    void refreshingBarsAreDimmed();
    void firstLoadShowsDashAndStatus();
    void noNormalMallShowsStatusForEveryMall();
    void drawsHeaderBarsAndTrack();
    void drawsReferenceLine();
    void compactLayoutStartsBelowDesignThreshold();
    void minimumWindowRevenueFitsInCompactRows();
    void minimumWindowConversionFitsInCompactRows();
    void compactValueColumnWidensForLongValue();

private:
    static QImage render(SageMallCompareCard& card, int height = 311);
    static void verifyItemsFitInBody(const SageMallCompareCard& card, int expectedItemCount);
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
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, designMonthSales()),
                 allStatuses(SageMallSalesState::Normal));
    const QList<SageMallCompareRow>& rows = card.rows();

    QCOMPARE(card.sizeHint().width(), 322);
    QCOMPARE(card.periodText(), QStringLiteral("최근 30일 · 합계"));
    const QList<SageLabel*> labels = card.findChildren<SageLabel*>();
    QStringList labelTexts;
    for (const SageLabel* label : labels) {
        labelTexts.append(label->text());
    }
    QCOMPARE(labelTexts, QStringList({QStringLiteral("쇼핑몰 비교"), QStringLiteral("최근 30일 · 합계")}));
    QCOMPARE(card.hasReference(), false);
    QCOMPARE(rows.size(), 4);
    QCOMPARE(rows.at(0).m_name, QStringLiteral("스마트스토어"));
    QCOMPARE(rows.at(0).m_value, QStringLiteral("626,226,402 원"));
    QCOMPARE(rows.at(0).m_valueColor, QColor(47, 42, 36));
    QCOMPARE(rows.at(0).m_barRatio, 1.0);
    QCOMPARE(rows.at(0).m_barColor, QColor(47, 42, 36));
    QCOMPARE(rows.at(1).m_name, QStringLiteral("쿠팡 윙"));
    QCOMPARE(rows.at(1).m_value, QStringLiteral("378,422,560 원"));
    QCOMPARE(QString::number(rows.at(1).m_barRatio * 100.0, 'f', 1), QStringLiteral("60.4"));
    QCOMPARE(rows.at(1).m_barColor, QColor(154, 107, 63));
    QCOMPARE(rows.at(2).m_value, QStringLiteral("90,918,572 원"));
    QCOMPARE(QString::number(rows.at(2).m_barRatio * 100.0, 'f', 1), QStringLiteral("14.5"));
    QCOMPARE(rows.at(2).m_markerColor, QColor(122, 112, 100));
    QCOMPARE(rows.at(3).m_value, QStringLiteral("56,178,044 원"));
    QCOMPARE(QString::number(rows.at(3).m_barRatio * 100.0, 'f', 1), QStringLiteral("9.0"));
    QCOMPARE(rows.at(3).m_barColor, QColor(95, 127, 95));
}

void SageMallCompareCardTest::conversionShowsReferenceAndNotProvidedMall()
{
    SageMallCompareCard card;
    card.setPeriod(SageSalesPeriod::RecentMonth);
    card.setData(SageSalesSummary(SageSalesMetric::ConversionRate, designMonthSales()),
                 statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                            SageMallSalesState::NotProvided));
    const QList<SageMallCompareRow>& rows = card.rows();

    QCOMPARE(card.periodText(), QStringLiteral("최근 30일 · 기간 평균"));
    QCOMPARE(rows.at(0).m_name, QStringLiteral("쿠팡 윙"));
    QCOMPARE(rows.at(0).m_value, QStringLiteral("4.09%"));
    QCOMPARE(rows.at(1).m_name, QStringLiteral("스마트스토어"));
    QCOMPARE(QString::number(rows.at(1).m_barRatio * 100.0, 'f', 1), QStringLiteral("69.8"));
    QCOMPARE(rows.at(2).m_value, QStringLiteral("1.78%"));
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

void SageMallCompareCardTest::refreshingBarsAreDimmed()
{
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, designMonthSales()),
                 statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Refreshing,
                            SageMallSalesState::Refreshing));
    const QList<SageMallCompareRow>& rows = card.rows();

    QCOMPARE(rows.at(0).m_barColor, QColor(47, 42, 36));
    QCOMPARE(rows.at(2).m_name, QStringLiteral("CAFE24"));
    QCOMPARE(rows.at(2).m_value, QStringLiteral("90,918,572 원"));
    QCOMPARE(rows.at(2).m_valueColor, QColor(122, 112, 100));
    QCOMPARE(rows.at(2).m_markerColor, QColor(201, 191, 177));
    QCOMPARE(rows.at(2).m_barColor, QColor(220, 214, 205));
    QCOMPARE(rows.at(3).m_barColor, QColor(220, 214, 205));
}

void SageMallCompareCardTest::firstLoadShowsDashAndStatus()
{
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, {}), allStatuses(SageMallSalesState::Loading));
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
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, {}), allStatuses(SageMallSalesState::Error, cause));

    for (const SageMallCompareRow& row : card.rows()) {
        QCOMPARE(row.m_status, QStringLiteral("연동 오류 · 네트워크 연결 실패"));
        QCOMPARE(row.m_markerColor, QColor(180, 171, 160));
    }
    QCOMPARE(card.hasReference(), false);
}

void SageMallCompareCardTest::drawsHeaderBarsAndTrack()
{
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, designMonthSales()),
                 allStatuses(SageMallSalesState::Normal));
    const QImage image = render(card);

    QCOMPARE(image.width(), 322);
    QCOMPARE(image.pixelColor(0, 100), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(321, 100), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(16, 100), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(17, 100), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(304, 100), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(305, 100), QColor(255, 255, 255));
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
    card.setData(SageSalesSummary(SageSalesMetric::ConversionRate, designMonthSales()),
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
    QVERIFY2(rects.first().top() >= body.top() + 8, qPrintable(QString::number(rects.first().top())));
    QVERIFY2(rects.last().bottom() <= body.bottom() - 8, qPrintable(QString::number(rects.last().bottom())));
    for (int index = 1; index < rects.size(); ++index) {
        QVERIFY(rects.at(index).top() > rects.at(index - 1).bottom());
    }
    for (const QRect& rect : rects) {
        QCOMPARE(rect.left(), 17);
        QCOMPARE(rect.width(), 288);
    }
}

void SageMallCompareCardTest::compactLayoutStartsBelowDesignThreshold()
{
    SageMallCompareCard revenueCard;
    revenueCard.setData(SageSalesSummary(SageSalesMetric::Revenue, designMonthSales()),
                        allStatuses(SageMallSalesState::Normal));
    render(revenueCard, 1 + 38 + 12 + 4 * 34 + 8 + 12 + 1);
    QCOMPARE(revenueCard.bodyRect().height(), 168);
    QCOMPARE(revenueCard.isCompactLayout(), false);
    revenueCard.resize(revenueCard.width(), revenueCard.height() - 1);
    QTRY_COMPARE(revenueCard.bodyRect().height(), 168 - 1);
    QCOMPARE(revenueCard.isCompactLayout(), true);

    SageMallCompareCard conversionCard;
    conversionCard.setData(SageSalesSummary(SageSalesMetric::ConversionRate, designMonthSales()),
                           statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal,
                                      SageMallSalesState::Normal, SageMallSalesState::NotProvided));
    render(conversionCard, 1 + 38 + 12 + 4 * 34 + 8 + 16 + 12 + 1);
    QCOMPARE(conversionCard.bodyRect().height(), 184);
    QCOMPARE(conversionCard.isCompactLayout(), false);
    conversionCard.resize(conversionCard.width(), conversionCard.height() - 1);
    QTRY_COMPARE(conversionCard.bodyRect().height(), 184 - 1);
    QCOMPARE(conversionCard.isCompactLayout(), true);
}

void SageMallCompareCardTest::minimumWindowRevenueFitsInCompactRows()
{
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, designMonthSales()),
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
    QVERIFY(card.compactValueWidth() >= 104);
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
    card.setData(SageSalesSummary(SageSalesMetric::ConversionRate, designMonthSales()),
                 statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                            SageMallSalesState::NotProvided));
    const QImage image = render(card, 160);

    QCOMPARE(card.isCompactLayout(), true);
    verifyItemsFitInBody(card, 5);
    const QList<QRect> rects = card.itemRects();
    QCOMPARE(rects.last().height(), 16);
    QCOMPARE(card.compactValueWidth(), 104);
    const int barWidth = 288 - 12 - 8 - 84 - 8 - 104 - 8;
    QCOMPARE(barWidth, 64);
    const int referenceX = 129 + qRound(barWidth * card.referenceRatio());
    QCOMPARE(image.pixelColor(referenceX, rects.at(1).top() + 5 - 3), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(referenceX, rects.at(1).top() + 5 + 10 + 2), QColor(47, 42, 36));
    QCOMPARE(image.pixelColor(referenceX, rects.at(1).top() + 5 - 4), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(17, rects.last().top() + 8), QColor(47, 42, 36));
    QVERIFY(!columnHasColor(image.copy(129, rects.at(3).top(), 64, 20), 0, QColor(242, 238, 231)));
}

void SageMallCompareCardTest::compactValueColumnWidensForLongValue()
{
    QList<SageMallSalesDto> sales = designMonthSales();
    for (SageMallSalesDto& mallSales : sales) {
        for (SageSalesBinDto& bin : mallSales.m_currentBins) {
            bin.m_revenue *= 100.0;
        }
    }
    SageMallCompareCard card;
    card.setData(SageSalesSummary(SageSalesMetric::Revenue, sales), allStatuses(SageMallSalesState::Normal));
    render(card, 160);
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::ListStrong));
    const int longestValue = metrics.horizontalAdvance(card.rows().first().m_value);

    QVERIFY2(longestValue > 104, qPrintable(card.rows().first().m_value));
    QCOMPARE(card.compactValueWidth(), longestValue);
}

QTEST_MAIN(SageMallCompareCardTest)

#include "SageMallCompareCardTest.moc"
