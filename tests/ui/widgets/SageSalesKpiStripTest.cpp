#include "ui/widgets/SageSalesKpiStrip.h"

#include "SageTestDashboardSales.h"
#include "SageTestToolTip.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageBadge.h"

#include <QApplication>
#include <QColor>
#include <QDate>
#include <QDebug>
#include <QFontMetrics>
#include <QImage>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTextDocument>
#include <QTime>

using SageTestDashboardSales::allStatuses;
using SageTestDashboardSales::designMonthSales;
using SageTestDashboardSales::designMonthSalesOf;
using SageTestDashboardSales::makeStatus;
using SageTestDashboardSales::statusesOf;
using SageTestToolTip::shownText;

class SageSalesKpiStripTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void designMonthRevenueMatchesDesign();
    void conversionWritesNumberAndUnitApart();
    void refreshingMallsAreDimmed();
    void firstLoadShowsBadgesOnly();
    void noNormalMallShowsDashAndMessage();
    void rocketGrowthErrorBadgeNamesErrorKind();
    void errorCauseLineShowsNoToolTipWhenCauseFits();
    void errorCauseLineShowsShortCauseToolTipWhenCauseIsCut();
    void errorCauseToolTipShowsHtmlLikeCauseAsText();
    void emptyRangeShowsRangeBadges();
    void emptyRangeCauseFollowsRangeTime();
    void excludedMallsAreNamedInTotalLabel();
    void drawsTotalSurfaceBorderAndDivider();
    void valueFallsBackTo17pxWhenNarrow();
    void reportsValueWidthAtMinimumWindow();
    void totalLabelMatchesDesignAtWindowWidths();
    void totalLabelShortensInDesignOrderAsCellNarrows();

private:
    static void showStrip(SageSalesKpiStrip& strip, int width);
    static void setVisitorsNotProvidedData(SageSalesKpiStrip& strip);
    static QStringList visitorsNotProvidedForms();
    static qsizetype firstFittingFormIndex(const QStringList& forms, const QFontMetrics& metrics, int labelWidth);
};

void SageSalesKpiStripTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

void SageSalesKpiStripTest::showStrip(SageSalesKpiStrip& strip, int width)
{
    strip.resize(width, strip.height());
    strip.show();
    QVERIFY(QTest::qWaitForWindowExposed(&strip));
}

void SageSalesKpiStripTest::setVisitorsNotProvidedData(SageSalesKpiStrip& strip)
{
    strip.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    strip.setData(SageSalesSummary(SageSalesMetric::Visitors, SageSalesBasis{}, designMonthSalesOf({SageMall::Cafe24}),
                                   SageSalesPeriodRange()),
                  statusesOf(SageMallSalesState::NotProvided, SageMallSalesState::NotProvided,
                             SageMallSalesState::Normal, SageMallSalesState::Unlinked));
}

QStringList SageSalesKpiStripTest::visitorsNotProvidedForms()
{
    return {QStringLiteral("합계 · 1곳 (스마트스토어 · 쿠팡 윙 · 마켓컬리 제외)"),
            QStringLiteral("합계 · 1곳 (1곳 미연동 · 2곳 미제공)"), QStringLiteral("합계 · 1곳 (3곳 제외)"),
            QStringLiteral("합계 · 1곳")};
}

qsizetype SageSalesKpiStripTest::firstFittingFormIndex(const QStringList& forms, const QFontMetrics& metrics,
                                                       int labelWidth)
{
    qsizetype fitIndex = 0;
    while (fitIndex < forms.size() && metrics.horizontalAdvance(forms.at(fitIndex)) > labelWidth) {
        ++fitIndex;
    }
    return fitIndex;
}

void SageSalesKpiStripTest::designMonthRevenueMatchesDesign()
{
    SageSalesKpiStrip strip;
    strip.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    strip.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    const QList<SageSalesKpiCell>& cells = strip.cells();

    QCOMPARE(strip.height(), 96);
    QCOMPARE(cells.size(), 5);
    QCOMPARE(cells.at(0).m_label, QStringLiteral("합계 · 4곳"));
    QCOMPARE(cells.at(0).m_value, QStringLiteral("1,151,745,578"));
    QCOMPARE(cells.at(0).m_valueColor, QColor(47, 42, 36));
    QCOMPARE(cells.at(0).m_unit, QStringLiteral("원"));
    QCOMPARE(cells.at(0).m_delta, QStringLiteral("▲ 7.7%"));
    QCOMPARE(cells.at(0).m_sub, QStringLiteral("이전 30일 대비"));
    QCOMPARE(cells.at(1).m_label, QStringLiteral("스마트스토어"));
    QCOMPARE(cells.at(1).m_markerColor, QColor(47, 42, 36));
    QCOMPARE(cells.at(1).m_value, QStringLiteral("626,226,402"));
    QCOMPARE(cells.at(1).m_delta, QStringLiteral("▲ 13.5%"));
    QCOMPARE(cells.at(1).m_deltaColor, QColor(47, 42, 36));
    QCOMPARE(cells.at(1).m_sub, QStringLiteral("비중 54.4%"));
    QCOMPARE(cells.at(2).m_markerColor, QColor(154, 107, 63));
    QCOMPARE(cells.at(2).m_value, QStringLiteral("378,422,560"));
    QCOMPARE(cells.at(2).m_sub, QStringLiteral("비중 32.9%"));
    QCOMPARE(cells.at(3).m_value, QStringLiteral("90,918,572"));
    QCOMPARE(cells.at(3).m_delta, QStringLiteral("▼ 10.6%"));
    QCOMPARE(cells.at(3).m_deltaColor, QColor(184, 92, 74));
    QCOMPARE(cells.at(3).m_sub, QStringLiteral("비중 7.9%"));
    QCOMPARE(cells.at(4).m_markerColor, QColor(95, 127, 95));
    QCOMPARE(cells.at(4).m_value, QStringLiteral("56,178,044"));
    QCOMPARE(cells.at(4).m_delta, QStringLiteral("▲ 15.4%"));
    QCOMPARE(cells.at(4).m_sub, QStringLiteral("비중 4.9%"));
    const QList<SageBadge*> badges = strip.findChildren<SageBadge*>();
    for (const SageBadge* badge : badges) {
        QVERIFY(badge->isHidden());
    }
}

void SageSalesKpiStripTest::conversionWritesNumberAndUnitApart()
{
    SageSalesKpiStrip strip;
    strip.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    strip.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    const QList<SageSalesKpiCell>& cells = strip.cells();

    QCOMPARE(cells.at(0).m_label, QStringLiteral("전체 · 3곳 (마켓컬리 제외)"));
    QCOMPARE(cells.at(0).m_value, QStringLiteral("3.18"));
    QCOMPARE(cells.at(0).m_unit, QStringLiteral("%"));
    QCOMPARE(cells.at(0).m_delta, QStringLiteral("▲ 0.01%p"));
    QCOMPARE(cells.at(1).m_value, QStringLiteral("2.86"));
    QCOMPARE(cells.at(1).m_sub, QStringLiteral("전체 대비 −0.32%p"));
    QCOMPARE(cells.at(2).m_delta, QStringLiteral("– 0.00%p"));
    QCOMPARE(cells.at(2).m_sub, QStringLiteral("전체 대비 +0.91%p"));
    QCOMPARE(cells.at(3).m_delta, QStringLiteral("▼ 0.02%p"));
    QCOMPARE(cells.at(4).m_hasBadge, true);
    QCOMPARE(cells.at(4).m_badgeState, SageMallSalesState::NotProvided);
    QCOMPARE(cells.at(4).m_markerColor, QColor(180, 171, 160));
    QCOMPARE(cells.at(4).m_sub, QStringLiteral("API에 해당 지표 없음"));
    const SageBadge* kurlyBadge = strip.findChildren<SageBadge*>().at(3);
    QVERIFY(!kurlyBadge->isHidden());
    QCOMPARE(kurlyBadge->text(), QStringLiteral("미제공"));
    QCOMPARE(kurlyBadge->variant(), SageBadge::SageBadgeVariant::NotProvided);
}

void SageSalesKpiStripTest::refreshingMallsAreDimmed()
{
    SageSalesKpiStrip strip;
    strip.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    strip.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Refreshing,
                   SageMallSalesState::Refreshing));
    const QList<SageSalesKpiCell>& cells = strip.cells();

    QCOMPARE(cells.at(0).m_value, QStringLiteral("1,151,745,578"));
    QCOMPARE(cells.at(0).m_valueColor, QColor(122, 112, 100));
    QCOMPARE(cells.at(0).m_deltaColor, QColor(122, 112, 100));
    QCOMPARE(cells.at(0).m_sub, QStringLiteral("갱신 중"));
    QCOMPARE(cells.at(1).m_tag, QString());
    QCOMPARE(cells.at(1).m_valueColor, QColor(47, 42, 36));
    QCOMPARE(cells.at(3).m_tag, QStringLiteral("갱신 중"));
    QCOMPARE(cells.at(3).m_markerColor, QColor(201, 191, 177));
    QCOMPARE(cells.at(3).m_valueColor, QColor(122, 112, 100));
    QCOMPARE(cells.at(3).m_deltaColor, QColor(122, 112, 100));
    QCOMPARE(cells.at(3).m_sub, QStringLiteral("비중 7.9%"));
    QCOMPARE(cells.at(4).m_tag, QStringLiteral("갱신 중"));
}

void SageSalesKpiStripTest::firstLoadShowsBadgesOnly()
{
    SageSalesKpiStrip strip;
    strip.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::Loading));
    const QList<SageSalesKpiCell>& cells = strip.cells();

    QCOMPARE(cells.at(0).m_label, QStringLiteral("합계 · 0곳"));
    QCOMPARE(cells.at(0).m_value, QStringLiteral("—"));
    QCOMPARE(cells.at(0).m_valueColor, QColor(180, 171, 160));
    QCOMPARE(cells.at(0).m_unit, QString());
    QCOMPARE(cells.at(0).m_delta, QString());
    QCOMPARE(cells.at(0).m_sub, QStringLiteral("4곳 받는 중"));
    for (int cellIndex = 1; cellIndex < cells.size(); ++cellIndex) {
        QCOMPARE(cells.at(cellIndex).m_hasBadge, true);
        QCOMPARE(cells.at(cellIndex).m_value, QString());
        QCOMPARE(cells.at(cellIndex).m_sub, QStringLiteral("요청 중"));
    }
    const QList<SageBadge*> badges = strip.findChildren<SageBadge*>();
    for (const SageBadge* badge : badges) {
        QVERIFY(!badge->isHidden());
        QCOMPARE(badge->text(), QStringLiteral("불러오는 중"));
        QCOMPARE(badge->variant(), SageBadge::SageBadgeVariant::Loading);
    }
}

void SageSalesKpiStripTest::noNormalMallShowsDashAndMessage()
{
    const QString cause = QStringLiteral("네트워크 연결 실패");
    SageSalesKpiStrip strip;
    strip.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::Error, cause));
    const QList<SageSalesKpiCell>& cells = strip.cells();

    QCOMPARE(cells.at(0).m_value, QStringLiteral("—"));
    QCOMPARE(cells.at(0).m_valueColor, QColor(180, 171, 160));
    QCOMPARE(cells.at(0).m_sub, QStringLiteral("정상 쇼핑몰 없음"));
    QCOMPARE(cells.at(2).m_sub, cause);
    QCOMPARE(cells.at(2).m_badgeState, SageMallSalesState::Error);
    QCOMPARE(strip.findChildren<SageBadge*>().at(1)->text(), QStringLiteral("연동 오류"));
}

void SageSalesKpiStripTest::rocketGrowthErrorBadgeNamesErrorKind()
{
    const QString cause = QStringLiteral("인증 만료 (HTTP 401)");
    QList<SageMallSalesStatusDto> statuses = allStatuses(SageMallSalesState::Error, cause);
    statuses[1].m_errorKind = SageMallErrorKind::RocketGrowth;
    SageSalesKpiStrip strip;
    strip.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()), statuses);
    const QList<SageSalesKpiCell>& cells = strip.cells();
    const QList<SageBadge*> badges = strip.findChildren<SageBadge*>();

    QCOMPARE(cells.at(2).m_badgeState, SageMallSalesState::Error);
    QCOMPARE(cells.at(2).m_sub, cause);
    QCOMPARE(badges.at(0)->text(), QStringLiteral("연동 오류"));
    QCOMPARE(badges.at(1)->text(), QStringLiteral("로켓그로스 오류"));
    QCOMPARE(badges.at(1)->variant(), badges.at(0)->variant());
}

void SageSalesKpiStripTest::errorCauseLineShowsNoToolTipWhenCauseFits()
{
    QList<SageMallSalesStatusDto> statuses = statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal,
                                                        SageMallSalesState::Error, SageMallSalesState::Unlinked);
    statuses[2].m_errorCause = QStringLiteral("인증 만료 (HTTP 401)");
    statuses[2].m_errorServerResponse = QStringLiteral("{\"code\": 401, \"message\": \"Unauthorized\"}");
    SageSalesKpiStrip strip;
    strip.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    strip.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang}), SageSalesPeriodRange()),
                  statuses);
    showStrip(strip, 1171);
    const QList<SageSalesKpiCell>& cells = strip.cells();
    QCOMPARE(cells.at(3).m_sub, QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(cells.at(3).m_subToolTip, QStringLiteral("인증 만료 (HTTP 401)"));
    QVERIFY(cells.at(4).m_subToolTip.isEmpty());
    QVERIFY(cells.at(1).m_subToolTip.isEmpty());

    const int cellWidth = strip.width() / 5;
    for (int y = 0; y < strip.height(); ++y) {
        QVERIFY(strip.toolTipAt(QPoint(cellWidth * 3 + cellWidth / 2, y)).isEmpty());
    }
}

void SageSalesKpiStripTest::errorCauseLineShowsShortCauseToolTipWhenCauseIsCut()
{
    const QString longCause =
        QStringLiteral("연동 정보를 저장하지 못했습니다. · 사유: 설정 파일 저장 실패. 설정 폴더 권한을 확인하세요");
    QList<SageMallSalesStatusDto> statuses = statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal,
                                                        SageMallSalesState::Error, SageMallSalesState::Unlinked);
    statuses[2].m_errorCause = longCause;
    statuses[2].m_errorDetail = QStringLiteral("File=/settings/sageremy.ini");
    statuses[2].m_errorServerResponse = QStringLiteral("{\"code\": 401}");
    SageSalesKpiStrip strip;
    strip.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    strip.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang}), SageSalesPeriodRange()),
                  statuses);
    showStrip(strip, 1171);

    const int cellWidth = strip.width() / 5;
    QStringList errorCellToolTips;
    for (int y = 0; y < strip.height(); ++y) {
        errorCellToolTips.append(shownText(strip.toolTipAt(QPoint(cellWidth * 3 + cellWidth / 2, y))));
        QVERIFY(strip.toolTipAt(QPoint(cellWidth * 4 + cellWidth / 2, y)).isEmpty());
    }

    QVERIFY(errorCellToolTips.contains(longCause));
    QVERIFY(errorCellToolTips.constFirst().isEmpty());
    QVERIFY(errorCellToolTips.constLast().isEmpty());
}

void SageSalesKpiStripTest::errorCauseToolTipShowsHtmlLikeCauseAsText()
{
    const QString longCause =
        QStringLiteral("<b>연결</b> 실패 (HTTP 502) · 게이트웨이가 응답하지 않아 잠시 뒤 다시 요청해야 합니다");
    QList<SageMallSalesStatusDto> statuses = statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal,
                                                        SageMallSalesState::Error, SageMallSalesState::Unlinked);
    statuses[2].m_errorCause = longCause;
    statuses[2].m_errorServerResponse = QStringLiteral("<html><body>502</body></html>");
    SageSalesKpiStrip strip;
    strip.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    strip.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang}), SageSalesPeriodRange()),
                  statuses);
    showStrip(strip, 1171);
    const int cellWidth = strip.width() / 5;
    QString toolTip;
    for (int y = 0; y < strip.height() && toolTip.isEmpty(); ++y) {
        toolTip = strip.toolTipAt(QPoint(cellWidth * 3 + cellWidth / 2, y));
    }

    QVERIFY(Qt::mightBeRichText(toolTip));
    QCOMPARE(shownText(toolTip), longCause);
}

void SageSalesKpiStripTest::emptyRangeShowsRangeBadges()
{
    SageSalesKpiStrip strip;
    strip.setPeriodRange(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(0, 0)));
    strip.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  statusesOf(SageMallSalesState::EmptyRange, SageMallSalesState::Unlinked,
                             SageMallSalesState::EmptyRange, SageMallSalesState::EmptyRange));
    const QList<SageSalesKpiCell>& cells = strip.cells();

    QCOMPARE(cells.at(0).m_label, QStringLiteral("합계 · 0곳"));
    QCOMPARE(cells.at(0).m_value, QStringLiteral("—"));
    QCOMPARE(cells.at(0).m_sub, QStringLiteral("정상 쇼핑몰 없음"));
    QCOMPARE(cells.at(1).m_badgeState, SageMallSalesState::EmptyRange);
    QCOMPARE(cells.at(1).m_markerColor, QColor(180, 171, 160));
    QCOMPARE(cells.at(1).m_sub, QStringLiteral("00:00 ~ 00:00 · 요청 안 함"));
    QCOMPARE(cells.at(2).m_badgeState, SageMallSalesState::Unlinked);
    QCOMPARE(cells.at(2).m_sub, QStringLiteral("설정 파일에 연동 정보 없음"));
    const QList<SageBadge*> badges = strip.findChildren<SageBadge*>();
    QCOMPARE(badges.at(0)->text(), QStringLiteral("범위 없음"));
    QCOMPARE(badges.at(0)->variant(), SageBadge::SageBadgeVariant::EmptyRange);
    QCOMPARE(badges.at(1)->text(), QStringLiteral("미연동"));
    QVERIFY(!badges.at(0)->isHidden());
}

void SageSalesKpiStripTest::emptyRangeCauseFollowsRangeTime()
{
    SageSalesKpiStrip strip;
    strip.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::EmptyRange));
    strip.setPeriodRange(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(14, 0), QTime(14, 0)));
    const QList<SageSalesKpiCell>& cells = strip.cells();

    QCOMPARE(cells.size(), 5);
    for (int cellIndex = 1; cellIndex < cells.size(); ++cellIndex) {
        QCOMPARE(cells.at(cellIndex).m_badgeState, SageMallSalesState::EmptyRange);
        QCOMPARE(cells.at(cellIndex).m_sub, QStringLiteral("14:00 ~ 14:00 · 요청 안 함"));
    }
}

void SageSalesKpiStripTest::excludedMallsAreNamedInTotalLabel()
{
    SageSalesKpiStrip strip;
    strip.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    strip.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang}), SageSalesPeriodRange()),
                  {makeStatus(SageMall::Naver, SageMallSalesState::Normal),
                   makeStatus(SageMall::Coupang, SageMallSalesState::Normal),
                   makeStatus(SageMall::Cafe24, SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)")),
                   makeStatus(SageMall::Kurly, SageMallSalesState::Loading)});
    const QList<SageSalesKpiCell>& cells = strip.cells();

    QCOMPARE(cells.at(0).m_label, QStringLiteral("합계 · 2곳 (CAFE24 · 마켓컬리 제외)"));
    QCOMPARE(cells.at(0).m_value, QStringLiteral("1,004,648,962"));
    QCOMPARE(cells.at(0).m_delta, QStringLiteral("▲ 9.3%"));
    QCOMPARE(cells.at(1).m_sub, QStringLiteral("비중 62.3%"));
    QCOMPARE(cells.at(3).m_sub, QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(cells.at(4).m_sub, QStringLiteral("요청 중"));
}

void SageSalesKpiStripTest::drawsTotalSurfaceBorderAndDivider()
{
    SageSalesKpiStrip strip;
    strip.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    showStrip(strip, 1171);
    const QImage image = strip.grab().toImage();

    QCOMPARE(image.pixelColor(0, 90), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(1170, 90), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(3, 90), QColor(247, 242, 234));
    int dividerCount = 0;
    for (int x = 1; x < 1170; ++x) {
        if (image.pixelColor(x, 90) == QColor(237, 232, 224)) {
            ++dividerCount;
        }
    }
    QCOMPARE(dividerCount, 4);
}

void SageSalesKpiStripTest::valueFallsBackTo17pxWhenNarrow()
{
    SageSalesKpiStrip strip;
    strip.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    showStrip(strip, 1171);
    QCOMPARE(strip.valuePixelSize(0), 22);
    QCOMPARE(strip.valuePixelSize(1), 22);

    strip.resize(600, strip.height());
    QTest::qWait(0);
    QCOMPARE(strip.valuePixelSize(0), 17);
}

void SageSalesKpiStripTest::reportsValueWidthAtMinimumWindow()
{
    SageSalesKpiStrip strip;
    strip.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    showStrip(strip, 960);
    for (int cellIndex = 0; cellIndex < strip.cells().size(); ++cellIndex) {
        qInfo() << "KPI cell" << cellIndex << strip.cells().at(cellIndex).m_value << "px"
                << strip.valuePixelSize(cellIndex);
    }
}

void SageSalesKpiStripTest::totalLabelMatchesDesignAtWindowWidths()
{
    const QStringList forms = visitorsNotProvidedForms();
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    for (const QString& form : forms) {
        qInfo() << "KPI total label form width" << metrics.horizontalAdvance(form) << form;
    }
    SageSalesKpiStrip strip;
    setVisitorsNotProvidedData(strip);
    QCOMPARE(strip.cells().at(0).m_label, forms.at(0));

    showStrip(strip, 1171);
    qInfo() << "KPI total label width at 1440 window" << strip.labelWidth(0);
    QCOMPARE(strip.labelWidth(0), 202);
    QCOMPARE(strip.displayedLabel(0), QStringLiteral("합계 · 1곳 (1곳 미연동 · 2곳 미제공)"));

    strip.resize(960, strip.height());
    QTest::qWait(0);
    const int minimumWindowLabelWidth = strip.labelWidth(0);
    qInfo() << "KPI total label width at minimum window" << minimumWindowLabelWidth;
    QCOMPARE(minimumWindowLabelWidth, 160);
    const qsizetype fitIndex = firstFittingFormIndex(forms, metrics, minimumWindowLabelWidth);
    QVERIFY(fitIndex < forms.size());
    QCOMPARE(strip.displayedLabel(0), forms.at(fitIndex));
    if (metrics.horizontalAdvance(forms.at(1)) > minimumWindowLabelWidth) {
        QCOMPARE(strip.displayedLabel(0), QStringLiteral("합계 · 1곳 (3곳 제외)"));
    }
}

void SageSalesKpiStripTest::totalLabelShortensInDesignOrderAsCellNarrows()
{
    const QStringList forms = visitorsNotProvidedForms();
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    SageSalesKpiStrip strip;
    setVisitorsNotProvidedData(strip);
    showStrip(strip, 1600);
    const int cellCount = static_cast<int>(strip.cells().size());
    const int fineStepLabelWidth = metrics.horizontalAdvance(forms.last()) + cellCount;
    QSet<int> visitedLabelWidths;
    QStringList shownForms;
    bool isElided = false;
    int width = 1600;
    while (width >= 200 && !isElided) {
        strip.resize(width, strip.height());
        QTest::qWait(0);
        const int labelWidth = strip.labelWidth(0);
        visitedLabelWidths.insert(labelWidth);
        const QString shown = strip.displayedLabel(0);
        const qsizetype fitIndex = firstFittingFormIndex(forms, metrics, labelWidth);
        if (fitIndex == forms.size()) {
            QVERIFY(shown != forms.last());
            QCOMPARE(shown, metrics.elidedText(forms.last(), Qt::ElideRight, labelWidth));
            isElided = true;
        } else {
            QCOMPARE(shown, forms.at(fitIndex));
            if (shownForms.isEmpty() || shownForms.constLast() != shown) {
                shownForms.append(shown);
            }
        }
        width -= labelWidth > fineStepLabelWidth ? cellCount : 1;
    }
    QVERIFY(isElided);
    QCOMPARE(shownForms, forms);
    for (const QString& form : forms) {
        const int formWidth = metrics.horizontalAdvance(form);
        QVERIFY2(visitedLabelWidths.contains(formWidth), qPrintable(form));
        QVERIFY2(visitedLabelWidths.contains(formWidth - 1), qPrintable(form));
    }
}

QTEST_MAIN(SageSalesKpiStripTest)

#include "SageSalesKpiStripTest.moc"
