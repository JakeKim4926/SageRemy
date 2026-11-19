#include "ui/widgets/SageSalesTrendChart.h"

#include "SageTestDashboardSales.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageSalesChartTooltip.h"
#include "ui/widgets/SageSalesTrendCard.h"

#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QDate>
#include <QEvent>
#include <QImage>
#include <QList>
#include <QMouseEvent>
#include <QObject>
#include <QPaintEvent>
#include <QPoint>
#include <QPointF>
#include <QPointer>
#include <QRect>
#include <QRegion>
#include <QScreen>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>
#include <QWidget>
#include <QtGlobal>

#include <cmath>

using SageTestDashboardSales::allStatuses;
using SageTestDashboardSales::designRecentSales;
using SageTestDashboardSales::designTodaySales;
using SageTestDashboardSales::makeStatus;
using SageTestDashboardSales::statusesOf;

namespace {

SageSalesPeriodRange recentRange(int dayCount)
{
    return SageSalesPeriodRange::fromRecentDays(dayCount, QDate(2026, 10, 7));
}

SageSalesPeriodRange todayRange(int hour, int minute)
{
    return SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(hour, minute));
}

void setChartData(SageSalesTrendChart& chart, const SageSalesPeriodRange& range, SageSalesMetric metric,
                  const QList<SageMallSalesDto>& sales, const QList<SageMallSalesStatusDto>& statuses)
{
    chart.setPeriodRange(range);
    chart.setData(SageSalesSummary(metric, SageSalesBasis{}, sales, SageSalesPeriodRange()), statuses);
}

QList<SageMallSalesDto> zeroSales(int binCount, const QList<SageMall>& malls)
{
    QList<SageMallSalesDto> salesList;
    for (const SageMall mall : malls) {
        SageMallSalesDto sales;
        sales.m_mall = mall;
        sales.m_currentBins = QList<SageSalesBinDto>(binCount);
        sales.m_previousBins = QList<SageSalesBinDto>(binCount);
        salesList.append(sales);
    }
    return salesList;
}

QList<SageMallSalesStatusDto> errorStatuses()
{
    QList<SageMallSalesStatusDto> statuses = statusesOf(SageMallSalesState::Normal, SageMallSalesState::Unlinked,
                                                        SageMallSalesState::Error, SageMallSalesState::Normal);
    statuses[2] = makeStatus(SageMall::Cafe24, SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    return statuses;
}

void hoverAt(QWidget& chart, double x)
{
    const QPointF localPosition(x, 100.0);
    QMouseEvent moveEvent(QEvent::MouseMove, localPosition, chart.mapToGlobal(localPosition), Qt::NoButton,
                          Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&chart, &moveEvent);
}

void hoverBin(SageSalesTrendChart& chart, int binIndex)
{
    hoverAt(chart, std::round(chart.binX(binIndex)));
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

QStringList yTickLabels(const SageSalesTrendChart& chart)
{
    QStringList labels;
    const QList<SageSalesTrendYTick> ticks = chart.yTicks();
    for (const SageSalesTrendYTick& tick : ticks) {
        labels.append(tick.m_label);
    }
    return labels;
}

QList<int> yTickRows(const SageSalesTrendChart& chart)
{
    QList<int> rows;
    const QList<SageSalesTrendYTick> ticks = chart.yTicks();
    for (const SageSalesTrendYTick& tick : ticks) {
        rows.append(tick.m_y);
    }
    return rows;
}

QStringList xTickLabels(const SageSalesTrendChart& chart)
{
    QStringList labels;
    const QList<SageSalesTrendXTick> ticks = chart.xTicks();
    for (const SageSalesTrendXTick& tick : ticks) {
        labels.append(tick.m_label);
    }
    return labels;
}

QList<int> xTickColumns(const SageSalesTrendChart& chart)
{
    QList<int> columns;
    const QList<SageSalesTrendXTick> ticks = chart.xTicks();
    for (const SageSalesTrendXTick& tick : ticks) {
        columns.append(tick.m_x);
    }
    return columns;
}

void leaveChart(QWidget& chart)
{
    QEvent leaveEvent(QEvent::Leave);
    QCoreApplication::sendEvent(&chart, &leaveEvent);
}

QImage windowImage(const QWidget& window)
{
    QCoreApplication::processEvents();
    return window.screen()->grabWindow(window.winId()).toImage();
}

QRegion visibleTooltipArea(const SageSalesTrendChart& chart)
{
    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    if (tooltip == nullptr || !tooltip->isVisible()) {
        return {};
    }
    return QRegion(tooltip->geometry().translated(-chart.mapTo(chart.window(), QPoint(0, 0))));
}

struct SageTrendChartCase
{
    SageSalesPeriodRange m_range{};
    QList<SageMallSalesDto> m_sales{};
};

QList<SageTrendChartCase> layerCases()
{
    return {{recentRange(7), designRecentSales(7)},
            {recentRange(30), designRecentSales(30)},
            {todayRange(14, 32), designTodaySales(14, 32)}};
}

QList<int> labelTops(const SageSalesTrendChart& chart)
{
    QList<int> tops;
    const QList<SageSalesTrendLabel> labels = chart.seriesLabels();
    for (const SageSalesTrendLabel& label : labels) {
        tops.append(static_cast<int>(chart.labelRect(label).top()));
    }
    return tops;
}

}

class SageTestPaintRegionRecorder : public QObject
{
    Q_OBJECT

public:
    QRegion region() const
    {
        return m_region;
    }

    void clearRegion()
    {
        m_region = QRegion();
    }

    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() == QEvent::Paint) {
            m_region += static_cast<QPaintEvent*>(event)->region();
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QRegion m_region{};
};

class SageSalesTrendChartTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void monthRevenueAxisMatchesDesign();
    void conversionAxisKeepsOneDecimal();
    void todayRevenueAxisMatchesDesign();
    void selectedHoursStartAxisAndTooltipAtStartHour();
    void markersCoverAllPointsUpToSevenBins();
    void endLabelsKeepMinimumGap();
    void endLabelsShiftUpAtPlotBottom();
    void singlePointSitsAtPlotCenter();
    void allZeroValuesKeepOnlyZeroTick();
    void refreshingSeriesUseRefreshingColors();
    void firstLoadShowsProgressWithoutAxes();
    void partialLoadCountsLinkedMalls();
    void noNormalMallShowsEmptyMessage();
    void emptyRangeShowsRangeMessageWithoutAxes();
    void emptyRangeBodyFollowsRangeTime();
    void tooltipListsMallsByValueAndStatesLast();
    void tooltipNamesRocketGrowthError();
    void tooltipStaysRightOfGuideAtLeftEdge();
    void tooltipFlipsLeftAtRightEdge();
    void conversionTooltipUsesTwoDecimalPercent();
    void refreshingTooltipRowsAreDimmed();
    void hoverReactsOnlyNearPlot();
    void guideLineIsDrawnAtHoveredBin();
    void tooltipHidesWhenMouseLeaves();
    void tooltipOverflowsCardInMinimumWindow();
    void tooltipFollowsChartResize();
    void tooltipFollowsAncestorMove();
    void tooltipIsDeletedWithChart();
    void reusedLayersMatchFreshPaintWhileHoverMoves();
    void layersFollowDataRangeAndMetricChanges();
    void layersFollowResize();
    void hoverMoveRepaintsOnlyHoverBands();

private:
    static bool showChart(SageSalesTrendChart& chart, int width, int height);
    static QImage freshChartImage(const SageSalesPeriodRange& range, SageSalesMetric metric,
                                  const QList<SageMallSalesDto>& sales, const QList<SageMallSalesStatusDto>& statuses,
                                  const QSize& size, int hoverIndex);
};

void SageSalesTrendChartTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

bool SageSalesTrendChartTest::showChart(SageSalesTrendChart& chart, int width, int height)
{
    chart.resize(width, height);
    chart.show();
    return QTest::qWaitForWindowExposed(&chart);
}

QImage SageSalesTrendChartTest::freshChartImage(const SageSalesPeriodRange& range, SageSalesMetric metric,
                                                const QList<SageMallSalesDto>& sales,
                                                const QList<SageMallSalesStatusDto>& statuses, const QSize& size,
                                                int hoverIndex)
{
    SageSalesTrendChart chart;
    setChartData(chart, range, metric, sales, statuses);
    if (!showChart(chart, size.width(), size.height())) {
        return {};
    }
    if (hoverIndex != -1) {
        hoverBin(chart, hoverIndex);
    }
    return windowImage(chart);
}

void SageSalesTrendChartTest::monthRevenueAxisMatchesDesign()
{
    SageSalesTrendChart chart;
    chart.resize(833, 271);
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 allStatuses(SageMallSalesState::Normal));

    QCOMPARE(chart.binCount(), 30);
    QCOMPARE(chart.plotRect().left(), 64);
    QCOMPARE(chart.plotRect().left() + chart.plotRect().width(), 713);
    QCOMPARE(chart.plotRect().top(), 16);
    QCOMPARE(chart.plotRect().top() + chart.plotRect().height(), 241);
    QCOMPARE(yTickLabels(chart), QStringList({QStringLiteral("0"), QStringLiteral("1000만"), QStringLiteral("2000만"),
                                              QStringLiteral("3000만")}));
    QCOMPARE(yTickRows(chart), QList<int>({241, 166, 91, 16}));
    QCOMPARE(xTickLabels(chart), QStringList({QStringLiteral("09.07"), QStringLiteral("09.14"), QStringLiteral("09.21"),
                                              QStringLiteral("09.28"), QStringLiteral("10.06")}));
    QCOMPARE(xTickColumns(chart), QList<int>({64, 221, 377, 534, 713}));
}

void SageSalesTrendChartTest::conversionAxisKeepsOneDecimal()
{
    SageSalesTrendChart chart;
    chart.resize(833, 271);
    setChartData(chart, recentRange(30), SageSalesMetric::ConversionRate, designRecentSales(30),
                 statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                            SageMallSalesState::NotProvided));

    QCOMPARE(yTickLabels(chart), QStringList({QStringLiteral("0"), QStringLiteral("2.0%"), QStringLiteral("4.0%"),
                                              QStringLiteral("6.0%")}));
    QCOMPARE(yTickRows(chart), QList<int>({241, 166, 91, 16}));
}

void SageSalesTrendChartTest::todayRevenueAxisMatchesDesign()
{
    SageSalesTrendChart chart;
    chart.resize(833, 271);
    setChartData(chart, todayRange(14, 32), SageSalesMetric::Revenue, designTodaySales(14, 32),
                 allStatuses(SageMallSalesState::Normal));

    QCOMPARE(chart.binCount(), 15);
    QCOMPARE(yTickLabels(chart), QStringList({QStringLiteral("0"), QStringLiteral("50만"), QStringLiteral("100만"),
                                              QStringLiteral("150만")}));
    QCOMPARE(yTickRows(chart), QList<int>({241, 166, 91, 16}));
    QCOMPARE(xTickLabels(chart), QStringList({QStringLiteral("0시"), QStringLiteral("2시"), QStringLiteral("4시"),
                                              QStringLiteral("6시"), QStringLiteral("8시"), QStringLiteral("10시"),
                                              QStringLiteral("12시"), QStringLiteral("14시")}));
    QCOMPARE(xTickColumns(chart), QList<int>({64, 157, 249, 342, 435, 528, 620, 713}));
}

void SageSalesTrendChartTest::selectedHoursStartAxisAndTooltipAtStartHour()
{
    QList<SageMallSalesDto> sales = designTodaySales(12, 60);
    for (SageMallSalesDto& mallSales : sales) {
        mallSales.m_currentBins = mallSales.m_currentBins.mid(9);
        mallSales.m_previousBins = mallSales.m_previousBins.mid(9);
    }
    SageSalesTrendChart chart;
    setChartData(chart, SageSalesPeriodRange::fromTodayHours(QDate(2026, 10, 7), QTime(9, 0), QTime(13, 0)),
                 SageSalesMetric::Revenue, sales, allStatuses(SageMallSalesState::Normal));
    QVERIFY(showChart(chart, 833, 271));

    QCOMPARE(chart.binCount(), 4);
    QCOMPARE(xTickLabels(chart), QStringList({QStringLiteral("9시"), QStringLiteral("10시"), QStringLiteral("11시"),
                                              QStringLiteral("12시")}));
    hoverBin(chart, 0);
    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    QVERIFY(tooltip != nullptr);
    QCOMPARE(tooltip->title(), QStringLiteral("09:00 ~ 10:00"));
    QCOMPARE(tooltip->rows().at(0).m_name, QStringLiteral("스마트스토어"));
    QCOMPARE(tooltip->rows().at(0).m_value, QStringLiteral("984,279 원"));
    hoverBin(chart, 3);
    QCOMPARE(tooltip->title(), QStringLiteral("12:00 ~ 13:00"));
}

void SageSalesTrendChartTest::markersCoverAllPointsUpToSevenBins()
{
    SageSalesTrendChart weekChart;
    weekChart.resize(833, 271);
    setChartData(weekChart, recentRange(7), SageSalesMetric::Revenue, designRecentSales(7),
                 allStatuses(SageMallSalesState::Normal));
    QCOMPARE(weekChart.binCount(), 7);
    QCOMPARE(weekChart.hasAllMarkers(), true);
    QCOMPARE(xTickColumns(weekChart), QList<int>({64, 172, 280, 389, 497, 605, 713}));

    SageSalesTrendChart eightDayChart;
    eightDayChart.resize(833, 271);
    setChartData(eightDayChart, recentRange(8), SageSalesMetric::Revenue, designRecentSales(8),
                 allStatuses(SageMallSalesState::Normal));
    QCOMPARE(eightDayChart.hasAllMarkers(), false);

    SageSalesTrendChart monthChart;
    monthChart.resize(833, 271);
    setChartData(monthChart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 allStatuses(SageMallSalesState::Normal));
    QCOMPARE(monthChart.hasAllMarkers(), false);
}

void SageSalesTrendChartTest::endLabelsKeepMinimumGap()
{
    SageSalesTrendChart chart;
    chart.resize(833, 271);
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 allStatuses(SageMallSalesState::Normal));
    const QList<SageSalesTrendLabel> labels = chart.seriesLabels();

    QCOMPARE(labels.size(), 4);
    QCOMPARE(labels.at(0).m_text, QStringLiteral("스마트스토어"));
    QCOMPARE(labels.at(2).m_text, QStringLiteral("CAFE24"));
    QCOMPARE(labels.at(3).m_text, QStringLiteral("마켓컬리"));
    QCOMPARE(labels.at(0).m_end.x(), 713.0);
    QCOMPARE(chart.labelRect(labels.at(0)).left(), 729.0);
    QCOMPARE(labelTops(chart), QList<int>({76, 146, 213, 229}));
    QCOMPARE(labels.at(2).m_center, labels.at(2).m_end.y());
    QCOMPARE(labels.at(3).m_center, labels.at(2).m_center + 16.0);
    QVERIFY(labels.at(3).m_center > labels.at(3).m_end.y());
}

void SageSalesTrendChartTest::endLabelsShiftUpAtPlotBottom()
{
    SageSalesTrendChart chart;
    chart.resize(833, 271);
    setChartData(chart, todayRange(14, 32), SageSalesMetric::Revenue, designTodaySales(14, 32),
                 allStatuses(SageMallSalesState::Normal));
    const QList<SageSalesTrendLabel> labels = chart.seriesLabels();

    QCOMPARE(labelTops(chart), QList<int>({147, 181, 218, 234}));
    QVERIFY(qFuzzyCompare(labels.at(3).m_center, 241.0));
    QVERIFY(qFuzzyCompare(labels.at(2).m_center, 225.0));
}

void SageSalesTrendChartTest::singlePointSitsAtPlotCenter()
{
    SageSalesTrendChart chart;
    chart.resize(833, 271);
    setChartData(chart, todayRange(0, 12), SageSalesMetric::Revenue, designTodaySales(0, 12),
                 allStatuses(SageMallSalesState::Normal));

    QCOMPARE(chart.binCount(), 1);
    QCOMPARE(chart.hasAllMarkers(), true);
    const QList<QPointF> points = chart.seriesPoints(SageMall::Naver);
    QCOMPARE(points.size(), 1);
    QCOMPARE(points.at(0).x(), 388.5);
    QCOMPARE(xTickLabels(chart), QStringList({QStringLiteral("0시")}));
    QCOMPARE(xTickColumns(chart), QList<int>({389}));
    QCOMPARE(yTickLabels(chart), QStringList({QStringLiteral("0"), QStringLiteral("2만"), QStringLiteral("4만"),
                                              QStringLiteral("6만"), QStringLiteral("8만")}));
    QCOMPARE(yTickRows(chart), QList<int>({241, 185, 129, 72, 16}));
    QCOMPARE(labelTops(chart), QList<int>({50, 115, 209, 225}));
}

void SageSalesTrendChartTest::allZeroValuesKeepOnlyZeroTick()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, zeroSales(30, SAGE_MALLS),
                 allStatuses(SageMallSalesState::Normal));
    QVERIFY(showChart(chart, 833, 271));
    const QRect plot = chart.plotRect();
    const int plotBottom = plot.top() + plot.height();

    QCOMPARE(chart.isEmptyState(), false);
    QCOMPARE(yTickLabels(chart), QStringList({QStringLiteral("0")}));
    QCOMPARE(yTickRows(chart), QList<int>({plotBottom}));
    for (const SageMall mall : SAGE_MALLS) {
        const QList<QPointF> points = chart.seriesPoints(mall);
        QCOMPARE(points.size(), 30);
        for (const QPointF& point : points) {
            QCOMPARE(point.y(), static_cast<double>(plotBottom));
        }
    }
    QCOMPARE(xTickLabels(chart), QStringList({QStringLiteral("09.07"), QStringLiteral("09.14"), QStringLiteral("09.21"),
                                              QStringLiteral("09.28"), QStringLiteral("10.06")}));
    QCOMPARE(xTickColumns(chart), QList<int>({64, 221, 377, 534, 713}));
    const QImage image = chart.grab().toImage();
    QVERIFY(!regionHasColor(image, plot, QColor(237, 232, 224)));

    SageSalesTrendChart dashedChart;
    setChartData(dashedChart, recentRange(30), SageSalesMetric::Revenue, zeroSales(30, {SageMall::Cafe24}),
                 statusesOf(SageMallSalesState::Unlinked, SageMallSalesState::Unlinked, SageMallSalesState::Normal,
                            SageMallSalesState::Unlinked));
    QVERIFY(showChart(dashedChart, 833, 271));
    const QRect dashedPlot = dashedChart.plotRect();
    const QRect baselineRow(dashedPlot.left(), dashedPlot.top() + dashedPlot.height(), dashedPlot.width(), 1);
    const QImage dashedImage = dashedChart.grab().toImage();
    QVERIFY(regionHasColor(dashedImage, baselineRow, QColor(220, 214, 205)));
    QVERIFY(!regionHasColor(dashedImage, dashedPlot, QColor(237, 232, 224)));
}

void SageSalesTrendChartTest::refreshingSeriesUseRefreshingColors()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Refreshing,
                            SageMallSalesState::Refreshing));
    QVERIFY(showChart(chart, 833, 271));
    const QList<SageSalesTrendLabel> labels = chart.seriesLabels();

    QCOMPARE(labels.at(2).m_text, QStringLiteral("CAFE24 · 갱신 중"));
    QCOMPARE(labels.at(2).m_textColor, QColor(122, 112, 100));
    QCOMPARE(labels.at(2).m_lineColor, QColor(201, 191, 177));
    QCOMPARE(labels.at(0).m_textColor, QColor(47, 42, 36));
    QCOMPARE(labels.at(0).m_lineColor, QColor(47, 42, 36));
    const QImage image = chart.grab().toImage();
    QVERIFY(regionHasColor(image, chart.plotRect(), QColor(201, 191, 177)));
}

void SageSalesTrendChartTest::firstLoadShowsProgressWithoutAxes()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, {}, allStatuses(SageMallSalesState::Loading));
    QVERIFY(showChart(chart, 833, 271));

    QCOMPARE(chart.isEmptyState(), true);
    QCOMPARE(chart.emptyTitle(), QStringLiteral("데이터를 받는 중입니다"));
    QCOMPARE(chart.emptyBody(), QStringLiteral("0 / 4곳 완료"));
    QCOMPARE(chart.hasEmptyProgress(), true);
    QCOMPARE(chart.emptyProgressPercent(), 0);
    QCOMPARE(chart.yTicks().size(), 0);
    QCOMPARE(chart.xTicks().size(), 0);
    const QImage image = chart.grab().toImage();
    QVERIFY(regionHasColor(image, chart.rect(), QColor(237, 232, 224)));
    QVERIFY(!regionHasColor(image, chart.rect(), QColor(154, 107, 63)));
    QVERIFY(!regionHasColor(image, chart.rect(), QColor(220, 214, 205)));
}

void SageSalesTrendChartTest::partialLoadCountsLinkedMalls()
{
    SageSalesTrendChart chart;
    chart.resize(833, 271);
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, {},
                 statusesOf(SageMallSalesState::Error, SageMallSalesState::Loading, SageMallSalesState::Unlinked,
                            SageMallSalesState::Loading));

    QCOMPARE(chart.emptyBody(), QStringLiteral("1 / 3곳 완료"));
    QCOMPARE(chart.emptyProgressPercent(), 33);
}

void SageSalesTrendChartTest::noNormalMallShowsEmptyMessage()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, {},
                 allStatuses(SageMallSalesState::Error, QStringLiteral("네트워크 연결 실패")));
    QVERIFY(showChart(chart, 833, 271));

    QCOMPARE(chart.isEmptyState(), true);
    QCOMPARE(chart.emptyTitle(), QStringLiteral("표시할 쇼핑몰이 없습니다"));
    QCOMPARE(chart.emptyBody(), QStringLiteral("연동 상태를 확인한 뒤 새로고침하세요"));
    QCOMPARE(chart.hasEmptyProgress(), false);
    QCOMPARE(chart.yTicks().size(), 0);
    QCOMPARE(chart.xTicks().size(), 0);
    const QImage image = chart.grab().toImage();
    QVERIFY(!regionHasColor(image, chart.rect(), QColor(237, 232, 224)));
    QVERIFY(!regionHasColor(image, chart.rect(), QColor(220, 214, 205)));

    hoverAt(chart, 300.0);
    QCOMPARE(chart.hoverIndex(), -1);
    QVERIFY(chart.findTooltip() == nullptr);
}

void SageSalesTrendChartTest::emptyRangeShowsRangeMessageWithoutAxes()
{
    SageSalesTrendChart chart;
    setChartData(chart, todayRange(0, 0), SageSalesMetric::Revenue, {},
                 statusesOf(SageMallSalesState::EmptyRange, SageMallSalesState::Unlinked,
                            SageMallSalesState::EmptyRange, SageMallSalesState::EmptyRange));
    QVERIFY(showChart(chart, 833, 271));

    QCOMPARE(chart.isEmptyState(), true);
    QCOMPARE(chart.emptyTitle(), QStringLiteral("선택한 범위가 비어 있습니다"));
    QCOMPARE(chart.emptyBody(), QStringLiteral("00:00 ~ 00:00 — 00:01부터 값이 표시됩니다"));
    QCOMPARE(chart.hasEmptyProgress(), false);
    QCOMPARE(chart.yTicks().size(), 0);
    QCOMPARE(chart.xTicks().size(), 0);
    const QImage image = chart.grab().toImage();
    QVERIFY(!regionHasColor(image, chart.rect(), QColor(237, 232, 224)));
    QVERIFY(!regionHasColor(image, chart.rect(), QColor(220, 214, 205)));
}

void SageSalesTrendChartTest::emptyRangeBodyFollowsRangeTime()
{
    SageSalesTrendChart chart;
    setChartData(chart, SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(14, 0), QTime(14, 0)),
                 SageSalesMetric::Revenue, {}, allStatuses(SageMallSalesState::EmptyRange));

    QCOMPARE(chart.isEmptyState(), true);
    QCOMPARE(chart.emptyTitle(), QStringLiteral("선택한 범위가 비어 있습니다"));
    QCOMPARE(chart.emptyBody(), QStringLiteral("14:00 ~ 14:00 — 14:01부터 값이 표시됩니다"));
}

void SageSalesTrendChartTest::tooltipListsMallsByValueAndStatesLast()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue,
                 designRecentSales(30, {SageMall::Naver, SageMall::Kurly}), errorStatuses());
    QVERIFY(showChart(chart, 833, 271));
    hoverBin(chart, 26);

    QCOMPARE(chart.hoverIndex(), 26);
    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    QVERIFY(tooltip != nullptr);
    QVERIFY(tooltip->isVisible());
    QCOMPARE(tooltip->title(), QStringLiteral("10.03 (토)"));
    QCOMPARE(tooltip->caption(), QStringLiteral("합계 28,322,993 원"));
    const QList<SageSalesTooltipRow>& rows = tooltip->rows();
    QCOMPARE(rows.size(), 4);
    QCOMPARE(rows.at(0).m_name, QStringLiteral("스마트스토어"));
    QCOMPARE(rows.at(0).m_value, QStringLiteral("26,694,928 원"));
    QCOMPARE(rows.at(0).m_markerColor, QColor(47, 42, 36));
    QCOMPARE(rows.at(0).m_valueColor, QColor(47, 42, 36));
    QCOMPARE(rows.at(0).m_isValueStrong, true);
    QCOMPARE(rows.at(1).m_name, QStringLiteral("마켓컬리"));
    QCOMPARE(rows.at(1).m_value, QStringLiteral("1,628,065 원"));
    QCOMPARE(rows.at(1).m_markerColor, QColor(95, 127, 95));
    QCOMPARE(rows.at(2).m_name, QStringLiteral("쿠팡 윙"));
    QCOMPARE(rows.at(2).m_value, QStringLiteral("미연동"));
    QCOMPARE(rows.at(2).m_markerColor, QColor(180, 171, 160));
    QCOMPARE(rows.at(2).m_nameColor, QColor(122, 112, 100));
    QCOMPARE(rows.at(2).m_valueColor, QColor(122, 112, 100));
    QCOMPARE(rows.at(2).m_isValueStrong, false);
    QCOMPARE(rows.at(3).m_name, QStringLiteral("CAFE24"));
    QCOMPARE(rows.at(3).m_value, QStringLiteral("연동 오류"));
    QCOMPARE(tooltip->size(), QSize(220, 141));
    QCOMPARE(tooltip->pos(), QPoint(415, 8));
}

void SageSalesTrendChartTest::tooltipNamesRocketGrowthError()
{
    QList<SageMallSalesStatusDto> statuses = errorStatuses();
    statuses[2].m_errorKind = SageMallErrorKind::RocketGrowth;
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue,
                 designRecentSales(30, {SageMall::Naver, SageMall::Kurly}), statuses);
    QVERIFY(showChart(chart, 833, 271));
    hoverBin(chart, 26);

    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    QVERIFY(tooltip != nullptr);
    QCOMPARE(tooltip->rows().at(2).m_value, QStringLiteral("미연동"));
    QCOMPARE(tooltip->rows().at(3).m_name, QStringLiteral("CAFE24"));
    QCOMPARE(tooltip->rows().at(3).m_value, QStringLiteral("로켓그로스 오류"));
}

void SageSalesTrendChartTest::tooltipStaysRightOfGuideAtLeftEdge()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 allStatuses(SageMallSalesState::Normal));
    QVERIFY(showChart(chart, 833, 271));
    hoverBin(chart, 0);

    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    QVERIFY(tooltip != nullptr);
    QCOMPARE(tooltip->title(), QStringLiteral("09.07 (월)"));
    QCOMPARE(tooltip->caption(), QStringLiteral("합계 36,210,395 원"));
    QStringList values;
    for (const SageSalesTooltipRow& row : tooltip->rows()) {
        values.append(row.m_value);
    }
    QCOMPARE(values, QStringList({QStringLiteral("18,651,384 원"), QStringLiteral("12,743,437 원"),
                                  QStringLiteral("3,228,300 원"), QStringLiteral("1,587,274 원")}));
    QCOMPARE(tooltip->pos(), QPoint(77, 8));
}

void SageSalesTrendChartTest::tooltipFlipsLeftAtRightEdge()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 allStatuses(SageMallSalesState::Normal));
    QVERIFY(showChart(chart, 833, 271));
    hoverBin(chart, 29);

    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    QVERIFY(tooltip != nullptr);
    QCOMPARE(tooltip->title(), QStringLiteral("10.06 (화)"));
    QCOMPARE(tooltip->caption(), QStringLiteral("합계 37,355,382 원"));
    QCOMPARE(tooltip->pos(), QPoint(482, 8));
    QCOMPARE(tooltip->x() + tooltip->width(), 713 + 1 - 12);
}

void SageSalesTrendChartTest::conversionTooltipUsesTwoDecimalPercent()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::ConversionRate, designRecentSales(30),
                 statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                            SageMallSalesState::NotProvided));
    QVERIFY(showChart(chart, 833, 271));
    hoverBin(chart, 26);

    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    QVERIFY(tooltip != nullptr);
    QCOMPARE(tooltip->caption(), QStringLiteral("전체 3.30%"));
    QStringList names;
    QStringList values;
    for (const SageSalesTooltipRow& row : tooltip->rows()) {
        names.append(row.m_name);
        values.append(row.m_value);
    }
    QCOMPARE(names, QStringList({QStringLiteral("쿠팡 윙"), QStringLiteral("스마트스토어"), QStringLiteral("CAFE24"),
                                 QStringLiteral("마켓컬리")}));
    QCOMPARE(values, QStringList({QStringLiteral("3.84%"), QStringLiteral("3.17%"), QStringLiteral("1.96%"),
                                  QStringLiteral("미제공")}));
}

void SageSalesTrendChartTest::refreshingTooltipRowsAreDimmed()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Refreshing,
                            SageMallSalesState::Refreshing));
    QVERIFY(showChart(chart, 833, 271));
    hoverBin(chart, 26);

    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    QVERIFY(tooltip != nullptr);
    const QList<SageSalesTooltipRow>& rows = tooltip->rows();
    QCOMPARE(rows.at(2).m_name, QStringLiteral("CAFE24"));
    QCOMPARE(rows.at(2).m_value, QStringLiteral("3,046,172 원"));
    QCOMPARE(rows.at(2).m_markerColor, QColor(201, 191, 177));
    QCOMPARE(rows.at(2).m_nameColor, QColor(47, 42, 36));
    QCOMPARE(rows.at(2).m_valueColor, QColor(122, 112, 100));
    QCOMPARE(rows.at(2).m_isValueStrong, true);
    QCOMPARE(tooltip->caption(), QStringLiteral("합계 43,670,530 원"));
}

void SageSalesTrendChartTest::hoverReactsOnlyNearPlot()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 allStatuses(SageMallSalesState::Normal));
    QVERIFY(showChart(chart, 833, 271));

    hoverAt(chart, 51.5);
    QCOMPARE(chart.hoverIndex(), -1);
    hoverAt(chart, 52.0);
    QCOMPARE(chart.hoverIndex(), 0);
    hoverAt(chart, 725.0);
    QCOMPARE(chart.hoverIndex(), 29);
    hoverAt(chart, 725.5);
    QCOMPARE(chart.hoverIndex(), -1);
    QVERIFY(!chart.findTooltip()->isVisible());
}

void SageSalesTrendChartTest::guideLineIsDrawnAtHoveredBin()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue,
                 designRecentSales(30, {SageMall::Naver, SageMall::Kurly}), errorStatuses());
    QVERIFY(showChart(chart, 833, 271));
    hoverBin(chart, 26);

    const QImage image = chart.grab().toImage();
    QCOMPARE(image.pixelColor(646, 20), QColor(110, 101, 91));
    QCOMPARE(image.pixelColor(646, 240), QColor(110, 101, 91));
    QVERIFY(image.pixelColor(645, 20) != QColor(110, 101, 91));
}

void SageSalesTrendChartTest::tooltipHidesWhenMouseLeaves()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 allStatuses(SageMallSalesState::Normal));
    QVERIFY(showChart(chart, 833, 271));
    hoverBin(chart, 10);
    QVERIFY(chart.findTooltip()->isVisible());

    QEvent leaveEvent(QEvent::Leave);
    QCoreApplication::sendEvent(&chart, &leaveEvent);
    QCOMPARE(chart.hoverIndex(), -1);
    QVERIFY(!chart.findTooltip()->isVisible());
}

void SageSalesTrendChartTest::tooltipOverflowsCardInMinimumWindow()
{
    QWidget host;
    host.resize(1229, 709);
    SageSalesTrendCard card(&host);
    card.setGeometry(245, 233, 622, 161);
    card.setPeriodRange(recentRange(30));
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designRecentSales(30), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesTrendChart& chart = card.chart();
    hoverBin(chart, 29);

    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    QVERIFY(tooltip != nullptr);
    QVERIFY(tooltip->parentWidget() == &host);
    QVERIFY(tooltip->isVisible());
    const QPoint chartOrigin = chart.mapTo(&host, QPoint(0, 0));
    QCOMPARE(chart.size(), QSize(620, 121));
    QCOMPARE(tooltip->y(), chartOrigin.y() + 8);
    QCOMPARE(tooltip->x() - chartOrigin.x(), 269);
    QVERIFY(tooltip->geometry().bottom() > card.geometry().bottom());
    QVERIFY(tooltip->geometry().bottom() < host.height());
}

void SageSalesTrendChartTest::tooltipFollowsChartResize()
{
    QWidget host;
    host.resize(1440, 860);
    SageSalesTrendCard card(&host);
    card.setGeometry(245, 233, 622, 161);
    card.setPeriodRange(recentRange(30));
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designRecentSales(30), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesTrendChart& chart = card.chart();
    hoverBin(chart, 29);
    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    QVERIFY(tooltip != nullptr);
    QCOMPARE(tooltip->x() - chart.mapTo(&host, QPoint(0, 0)).x(), 269);

    card.setGeometry(245, 233, 833, 312);
    QCoreApplication::processEvents();
    QCOMPARE(chart.size(), QSize(831, 272));
    QCOMPARE(chart.hoverIndex(), 29);
    QCOMPARE(tooltip->x() - chart.mapTo(&host, QPoint(0, 0)).x(), 480);
    QCOMPARE(tooltip->y() - chart.mapTo(&host, QPoint(0, 0)).y(), 8);
}

void SageSalesTrendChartTest::tooltipFollowsAncestorMove()
{
    QWidget host;
    host.resize(1440, 860);
    QWidget panel(&host);
    panel.setGeometry(221, 57, 1219, 779);
    SageSalesTrendCard card(&panel);
    card.setGeometry(24, 176, 833, 312);
    card.setPeriodRange(recentRange(30));
    card.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designRecentSales(30), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesTrendChart& chart = card.chart();
    hoverBin(chart, 10);
    const SageSalesChartTooltip* tooltip = chart.findTooltip();
    QVERIFY(tooltip != nullptr);
    const QPoint offsetBefore = tooltip->pos() - chart.mapTo(&host, QPoint(0, 0));

    card.move(24, 200);
    QCoreApplication::processEvents();
    QCOMPARE(tooltip->pos() - chart.mapTo(&host, QPoint(0, 0)), offsetBefore);

    panel.move(240, 80);
    QCoreApplication::processEvents();
    QCOMPARE(tooltip->pos() - chart.mapTo(&host, QPoint(0, 0)), offsetBefore);
    QCOMPARE(chart.hoverIndex(), 10);
}

void SageSalesTrendChartTest::tooltipIsDeletedWithChart()
{
    QWidget host;
    host.resize(1440, 860);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    QPointer<SageSalesChartTooltip> tooltip;
    {
        SageSalesTrendCard card(&host);
        card.setGeometry(245, 233, 833, 312);
        card.setPeriodRange(recentRange(30));
        card.setData(
            SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designRecentSales(30), SageSalesPeriodRange()),
            allStatuses(SageMallSalesState::Normal));
        card.show();
        QVERIFY(QTest::qWaitForWindowExposed(&host));
        hoverBin(card.chart(), 10);
        tooltip = host.findChild<SageSalesChartTooltip*>();
        QVERIFY(!tooltip.isNull());
        QVERIFY(tooltip->isVisible());
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(tooltip.isNull());
}

void SageSalesTrendChartTest::reusedLayersMatchFreshPaintWhileHoverMoves()
{
    const QList<SageTrendChartCase> chartCases = layerCases();
    for (const SageTrendChartCase& chartCase : chartCases) {
        const QList<SageMallSalesStatusDto> statuses = allStatuses(SageMallSalesState::Normal);
        SageSalesTrendChart chart;
        setChartData(chart, chartCase.m_range, SageSalesMetric::Revenue, chartCase.m_sales, statuses);
        QVERIFY(showChart(chart, 833, 271));
        QCOMPARE(windowImage(chart), freshChartImage(chartCase.m_range, SageSalesMetric::Revenue, chartCase.m_sales,
                                                     statuses, QSize(833, 271), -1));
        const qint64 gridKey = chart.gridLayerCacheKey();
        const qint64 seriesKey = chart.seriesLayerCacheKey();

        for (int binIndex = 0; binIndex < chart.binCount(); ++binIndex) {
            hoverBin(chart, binIndex);
            QCoreApplication::processEvents();
        }
        const int middleIndex = chart.binCount() / 2;
        hoverBin(chart, middleIndex);
        QCOMPARE(windowImage(chart), freshChartImage(chartCase.m_range, SageSalesMetric::Revenue, chartCase.m_sales,
                                                     statuses, QSize(833, 271), middleIndex));

        leaveChart(chart);
        QCOMPARE(windowImage(chart), freshChartImage(chartCase.m_range, SageSalesMetric::Revenue, chartCase.m_sales,
                                                     statuses, QSize(833, 271), -1));
        QCOMPARE(chart.gridLayerCacheKey(), gridKey);
        QCOMPARE(chart.seriesLayerCacheKey(), seriesKey);
    }
}

void SageSalesTrendChartTest::layersFollowDataRangeAndMetricChanges()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 allStatuses(SageMallSalesState::Normal));
    QVERIFY(showChart(chart, 833, 271));
    hoverBin(chart, 10);
    windowImage(chart);
    qint64 gridKey = chart.gridLayerCacheKey();
    qint64 seriesKey = chart.seriesLayerCacheKey();

    const QList<SageMallSalesDto> weekSales = designRecentSales(7, {SageMall::Naver, SageMall::Kurly});
    setChartData(chart, recentRange(7), SageSalesMetric::Revenue, weekSales, errorStatuses());
    hoverBin(chart, 3);
    QCOMPARE(windowImage(chart),
             freshChartImage(recentRange(7), SageSalesMetric::Revenue, weekSales, errorStatuses(), QSize(833, 271), 3));
    QVERIFY(chart.gridLayerCacheKey() != gridKey);
    QVERIFY(chart.seriesLayerCacheKey() != seriesKey);
    gridKey = chart.gridLayerCacheKey();
    seriesKey = chart.seriesLayerCacheKey();

    const SageSalesPeriodRange earlierWeek = SageSalesPeriodRange::fromRecentDays(7, QDate(2026, 9, 30));
    chart.setPeriodRange(earlierWeek);
    QCOMPARE(windowImage(chart),
             freshChartImage(earlierWeek, SageSalesMetric::Revenue, weekSales, errorStatuses(), QSize(833, 271), 3));
    QVERIFY(chart.gridLayerCacheKey() != gridKey);
    QVERIFY(chart.seriesLayerCacheKey() != seriesKey);
    gridKey = chart.gridLayerCacheKey();
    seriesKey = chart.seriesLayerCacheKey();

    chart.setData(SageSalesSummary(SageSalesMetric::Visitors, SageSalesBasis{}, weekSales, SageSalesPeriodRange()),
                  errorStatuses());
    QCOMPARE(windowImage(chart),
             freshChartImage(earlierWeek, SageSalesMetric::Visitors, weekSales, errorStatuses(), QSize(833, 271), 3));
    QVERIFY(chart.gridLayerCacheKey() != gridKey);
    QVERIFY(chart.seriesLayerCacheKey() != seriesKey);
}

void SageSalesTrendChartTest::layersFollowResize()
{
    const QList<SageMallSalesStatusDto> statuses = allStatuses(SageMallSalesState::Normal);
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30), statuses);
    QVERIFY(showChart(chart, 833, 271));
    hoverBin(chart, 10);
    windowImage(chart);
    const qint64 gridKey = chart.gridLayerCacheKey();
    const qint64 seriesKey = chart.seriesLayerCacheKey();

    chart.resize(620, 200);
    QCoreApplication::processEvents();
    hoverBin(chart, 12);
    QCOMPARE(windowImage(chart), freshChartImage(recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                                                 statuses, QSize(620, 200), 12));
    QVERIFY(chart.gridLayerCacheKey() != gridKey);
    QVERIFY(chart.seriesLayerCacheKey() != seriesKey);
}

void SageSalesTrendChartTest::hoverMoveRepaintsOnlyHoverBands()
{
    SageSalesTrendChart chart;
    setChartData(chart, recentRange(30), SageSalesMetric::Revenue, designRecentSales(30),
                 allStatuses(SageMallSalesState::Normal));
    QVERIFY(showChart(chart, 833, 271));
    windowImage(chart);
    SageTestPaintRegionRecorder recorder;
    chart.installEventFilter(&recorder);
    const QRegion band26(637, 0, 17, 271);
    const QRegion band27(660, 0, 17, 271);

    hoverBin(chart, 26);
    QRegion tooltipArea = visibleTooltipArea(chart);
    windowImage(chart);
    QCOMPARE(recorder.region().subtracted(tooltipArea), band26.subtracted(tooltipArea));

    recorder.clearRegion();
    hoverBin(chart, 27);
    tooltipArea += visibleTooltipArea(chart);
    windowImage(chart);
    QCOMPARE(recorder.region().subtracted(tooltipArea), band26.united(band27).subtracted(tooltipArea));

    recorder.clearRegion();
    leaveChart(chart);
    windowImage(chart);
    QCOMPARE(recorder.region().subtracted(tooltipArea), band27.subtracted(tooltipArea));
}

QTEST_MAIN(SageSalesTrendChartTest)

#include "SageSalesTrendChartTest.moc"
