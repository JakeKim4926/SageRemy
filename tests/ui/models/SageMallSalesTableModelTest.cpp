#include "ui/models/SageMallSalesTableModel.h"

#include "SageTestDashboardSales.h"
#include "SageTestToolTip.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/models/SageResultTotalCell.h"

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QList>
#include <QModelIndex>
#include <QObject>
#include <QSignalSpy>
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

namespace {

QString cellText(const SageMallSalesTableModel& model, int row, SageMallSalesColumn column)
{
    return model.index(row, static_cast<int>(column)).data().toString();
}

QVariant cellRole(const SageMallSalesTableModel& model, int row, SageMallSalesColumn column, SageMallSalesRole role)
{
    return model.index(row, static_cast<int>(column)).data(static_cast<int>(role));
}

QString headerText(const SageMallSalesTableModel& model, SageMallSalesColumn column)
{
    return model.headerData(static_cast<int>(column), Qt::Horizontal).toString();
}

Qt::Alignment headerAlignment(const SageMallSalesTableModel& model, SageMallSalesColumn column)
{
    return model.headerData(static_cast<int>(column), Qt::Horizontal, Qt::TextAlignmentRole).value<Qt::Alignment>();
}

QStringList rowTexts(const SageMallSalesTableModel& model, int row)
{
    QStringList texts;
    for (int column = 0; column < model.columnCount(); ++column) {
        texts.append(model.index(row, column).data().toString());
    }
    return texts;
}

QString totalText(const QList<SageResultTotalCell>& cells, SageMallSalesColumn column)
{
    for (const SageResultTotalCell& cell : cells) {
        if (cell.m_column == static_cast<int>(column)) {
            return cell.m_text;
        }
    }
    return QString();
}

SageResultTotalRole totalRole(const QList<SageResultTotalCell>& cells, SageMallSalesColumn column)
{
    for (const SageResultTotalCell& cell : cells) {
        if (cell.m_column == static_cast<int>(column)) {
            return cell.m_role;
        }
    }
    return SageResultTotalRole::Label;
}

}

class SageMallSalesTableModelTest : public QObject
{
    Q_OBJECT

private slots:
    void designMonthRevenueRowsMatchDesign();
    void designMonthRevenueTotalsMatchDesign();
    void headersFollowMetricAndPeriod();
    void headerAlignmentFollowsDesignColumns();
    void conversionWritesDifferenceFromTotal();
    void errorRowMergesCauseAndLastSuccess();
    void errorRowWithoutLastSuccessShowsRetryHint();
    void errorRowToolTipShowsShortCauseOnly();
    void errorRowToolTipShowsHtmlLikeCauseAsText();
    void unlinkedRowShowsSettingsPathAndFolderAction();
    void notProvidedRowExplainsMetric();
    void loadingRowShowsDashes();
    void emptyRangeRowShowsDashesAndBadge();
    void refreshingRowKeepsValuesAndMutesTotal();
    void noNormalMallClearsNoteAndTotal();
    void noteNamesExcludedMalls();
    void dataResetsModel();
    void rocketGrowthErrorRowPutsReasonFirst();
    void rocketGrowthErrorRowWithoutLastSuccessEndsWithReasonOnly();
    void refundUndeductedNoteFollowsOtherNote();
    void refundUndeductedNoteIsHiddenWhenNotApplicable();
};

void SageMallSalesTableModelTest::designMonthRevenueRowsMatchDesign()
{
    SageMallSalesTableModel model;
    model.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));

    QCOMPARE(model.rowCount(), 4);
    QCOMPARE(model.columnCount(), 7);
    QCOMPARE(rowTexts(model, 0),
             QStringList({QStringLiteral("1"), QStringLiteral("네이버 스마트스토어"), QStringLiteral("626,226,402"),
                          QStringLiteral("54.4%"), QStringLiteral("551,950,655"), QStringLiteral("▲ 13.5%"),
                          QStringLiteral("정상")}));
    QCOMPARE(rowTexts(model, 1),
             QStringList({QStringLiteral("2"), QStringLiteral("쿠팡 윙"), QStringLiteral("378,422,560"),
                          QStringLiteral("32.9%"), QStringLiteral("367,505,469"), QStringLiteral("▲ 3.0%"),
                          QStringLiteral("정상")}));
    QCOMPARE(rowTexts(model, 2),
             QStringList({QStringLiteral("3"), QStringLiteral("CAFE24 자사몰"), QStringLiteral("90,918,572"),
                          QStringLiteral("7.9%"), QStringLiteral("101,675,507"), QStringLiteral("▼ 10.6%"),
                          QStringLiteral("정상")}));
    QCOMPARE(rowTexts(model, 3),
             QStringList({QStringLiteral("4"), QStringLiteral("마켓컬리"), QStringLiteral("56,178,044"),
                          QStringLiteral("4.9%"), QStringLiteral("48,699,856"), QStringLiteral("▲ 15.4%"),
                          QStringLiteral("정상")}));
    QCOMPARE(cellRole(model, 2, SageMallSalesColumn::Delta, SageMallSalesRole::DeltaDirection)
                 .value<SageSalesDeltaDirection>(),
             SageSalesDeltaDirection::Down);
    QCOMPARE(cellRole(model, 0, SageMallSalesColumn::Mall, SageMallSalesRole::Mall).value<SageMall>(), SageMall::Naver);
    QCOMPARE(
        model.index(0, static_cast<int>(SageMallSalesColumn::Value)).data(Qt::TextAlignmentRole).value<Qt::Alignment>(),
        Qt::AlignRight | Qt::AlignVCenter);
    QCOMPARE(
        model.index(0, static_cast<int>(SageMallSalesColumn::Rank)).data(Qt::TextAlignmentRole).value<Qt::Alignment>(),
        Qt::AlignHCenter | Qt::AlignVCenter);
}

void SageMallSalesTableModelTest::designMonthRevenueTotalsMatchDesign()
{
    SageMallSalesTableModel model;
    model.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    const QList<SageResultTotalCell> cells = model.totalCells();

    QCOMPARE(totalText(cells, SageMallSalesColumn::Mall), QStringLiteral("합계 · 4곳"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Value), QStringLiteral("1,151,745,578"));
    QCOMPARE(totalRole(cells, SageMallSalesColumn::Value), SageResultTotalRole::AmountHighlight);
    QCOMPARE(totalText(cells, SageMallSalesColumn::Share), QStringLiteral("100.0%"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Previous), QStringLiteral("1,069,831,487"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Delta), QStringLiteral("▲ 7.7%"));
    QCOMPARE(totalRole(cells, SageMallSalesColumn::Delta), SageResultTotalRole::Amount);
    QCOMPARE(model.noteText(), QStringLiteral("금액은 원 단위 전체 표기"));
}

void SageMallSalesTableModelTest::headersFollowMetricAndPeriod()
{
    SageMallSalesTableModel model;
    QSignalSpy headerSpy(&model, &SageMallSalesTableModel::headerDataChanged);
    model.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    model.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));

    QCOMPARE(headerSpy.count(), 2);
    QCOMPARE(headerText(model, SageMallSalesColumn::Rank), QStringLiteral("순위"));
    QCOMPARE(headerText(model, SageMallSalesColumn::Mall), QStringLiteral("쇼핑몰"));
    QCOMPARE(headerText(model, SageMallSalesColumn::Value), QStringLiteral("총매출 (원)"));
    QCOMPARE(headerText(model, SageMallSalesColumn::Share), QStringLiteral("비중"));
    QCOMPARE(headerText(model, SageMallSalesColumn::Previous), QStringLiteral("이전 30일"));
    QCOMPARE(headerText(model, SageMallSalesColumn::Delta), QStringLiteral("증감"));
    QCOMPARE(headerText(model, SageMallSalesColumn::State), QStringLiteral("상태"));

    model.setPeriodRange(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(14, 32)));
    model.setData(
        SageSalesSummary(SageSalesMetric::Visitors, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    QCOMPARE(headerText(model, SageMallSalesColumn::Previous), QStringLiteral("어제 ~14:00"));
    QCOMPARE(headerText(model, SageMallSalesColumn::Value), QStringLiteral("방문고객수 (명)"));

    model.setData(SageSalesSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{}, designMonthSales(),
                                   SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::Normal));
    QCOMPARE(headerText(model, SageMallSalesColumn::Share), QStringLiteral("전체 대비"));
    QCOMPARE(headerText(model, SageMallSalesColumn::Previous), QStringLiteral("어제 같은 시간"));
}

void SageMallSalesTableModelTest::headerAlignmentFollowsDesignColumns()
{
    SageMallSalesTableModel model;

    QCOMPARE(headerAlignment(model, SageMallSalesColumn::Rank), Qt::AlignHCenter | Qt::AlignVCenter);
    QCOMPARE(headerAlignment(model, SageMallSalesColumn::Mall), Qt::AlignLeft | Qt::AlignVCenter);
    QCOMPARE(headerAlignment(model, SageMallSalesColumn::Value), Qt::AlignRight | Qt::AlignVCenter);
    QCOMPARE(headerAlignment(model, SageMallSalesColumn::Share), Qt::AlignRight | Qt::AlignVCenter);
    QCOMPARE(headerAlignment(model, SageMallSalesColumn::Previous), Qt::AlignRight | Qt::AlignVCenter);
    QCOMPARE(headerAlignment(model, SageMallSalesColumn::Delta), Qt::AlignRight | Qt::AlignVCenter);
    QCOMPARE(headerAlignment(model, SageMallSalesColumn::State), Qt::AlignHCenter | Qt::AlignVCenter);
}

void SageMallSalesTableModelTest::conversionWritesDifferenceFromTotal()
{
    SageMallSalesTableModel model;
    model.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    const QList<SageResultTotalCell> cells = model.totalCells();

    QCOMPARE(rowTexts(model, 0), QStringList({QStringLiteral("1"), QStringLiteral("쿠팡 윙"), QStringLiteral("4.09%"),
                                              QStringLiteral("+0.91%p"), QStringLiteral("4.10%"),
                                              QStringLiteral("– 0.00%p"), QStringLiteral("정상")}));
    QCOMPARE(cellText(model, 1, SageMallSalesColumn::Share), QStringLiteral("−0.32%p"));
    QCOMPARE(cellText(model, 2, SageMallSalesColumn::Delta), QStringLiteral("▼ 0.02%p"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Mall), QStringLiteral("전체 · 3곳"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Value), QStringLiteral("3.18%"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Share), QStringLiteral("—"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Previous), QStringLiteral("3.17%"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Delta), QStringLiteral("▲ 0.01%p"));
}

void SageMallSalesTableModelTest::errorRowMergesCauseAndLastSuccess()
{
    SageMallSalesStatusDto cafe24 =
        makeStatus(SageMall::Cafe24, SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    cafe24.m_lastSuccess = QDateTime(QDate(2026, 10, 6), QTime(23, 10), kstTimeZone());
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang}), SageSalesPeriodRange()),
                  {makeStatus(SageMall::Naver, SageMallSalesState::Normal),
                   makeStatus(SageMall::Coupang, SageMallSalesState::Normal), cafe24,
                   makeStatus(SageMall::Kurly, SageMallSalesState::Loading)});

    QCOMPARE(cellText(model, 2, SageMallSalesColumn::Rank), QStringLiteral("—"));
    QCOMPARE(cellText(model, 2, SageMallSalesColumn::Mall), QStringLiteral("CAFE24 자사몰"));
    QCOMPARE(cellRole(model, 2, SageMallSalesColumn::Value, SageMallSalesRole::IsMessage).toBool(), true);
    QCOMPARE(cellText(model, 2, SageMallSalesColumn::Value), QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(cellRole(model, 2, SageMallSalesColumn::Value, SageMallSalesRole::Detail).toString(),
             QStringLiteral("마지막 성공 10.06 23:10 · 새로고침하면 다시 요청합니다"));
    QCOMPARE(cellRole(model, 2, SageMallSalesColumn::Value, SageMallSalesRole::DetailForms).toStringList(),
             QStringList({QStringLiteral("마지막 성공 10.06 23:10 · 새로고침하면 다시 요청합니다"),
                          QStringLiteral("마지막 성공 10.06 23:10")}));
    QCOMPARE(cellRole(model, 2, SageMallSalesColumn::Value, SageMallSalesRole::HasFolderAction).toBool(), false);
    QCOMPARE(cellRole(model, 2, SageMallSalesColumn::Value, SageMallSalesRole::HasErrorDetailAction).toBool(), true);
    QCOMPARE(cellRole(model, 2, SageMallSalesColumn::Share, SageMallSalesRole::HasErrorDetailAction).toBool(), false);
    QCOMPARE(cellRole(model, 0, SageMallSalesColumn::Value, SageMallSalesRole::HasErrorDetailAction).toBool(), false);
    QCOMPARE(
        model.index(2, static_cast<int>(SageMallSalesColumn::Value)).data(Qt::TextAlignmentRole).value<Qt::Alignment>(),
        Qt::AlignLeft | Qt::AlignVCenter);
    QCOMPARE(cellText(model, 2, SageMallSalesColumn::State), QStringLiteral("연동 오류"));
    cafe24.m_errorKind = SageMallErrorKind::RocketGrowth;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang}), SageSalesPeriodRange()),
                  {makeStatus(SageMall::Naver, SageMallSalesState::Normal),
                   makeStatus(SageMall::Coupang, SageMallSalesState::Normal), cafe24,
                   makeStatus(SageMall::Kurly, SageMallSalesState::Loading)});
    QCOMPARE(cellText(model, 2, SageMallSalesColumn::State), QStringLiteral("로켓그로스 오류"));
    QCOMPARE(cellText(model, 2, SageMallSalesColumn::Value), QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(cellText(model, 1, SageMallSalesColumn::Share), QStringLiteral("37.7%"));
}

void SageMallSalesTableModelTest::errorRowWithoutLastSuccessShowsRetryHint()
{
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::Error, QStringLiteral("네트워크 연결 실패")));

    QCOMPARE(cellRole(model, 0, SageMallSalesColumn::Value, SageMallSalesRole::Detail).toString(),
             QStringLiteral("새로고침하면 다시 요청합니다"));
}

void SageMallSalesTableModelTest::errorRowToolTipShowsShortCauseOnly()
{
    SageMallSalesStatusDto cafe24 =
        makeStatus(SageMall::Cafe24, SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    cafe24.m_errorDetail = QStringLiteral("Key=code Value=401 (number)");
    cafe24.m_errorRequest = QStringLiteral("orders/count start_date=2026-10-01");
    cafe24.m_errorServerResponse = QStringLiteral("{\"code\": 401, \"message\": \"Unauthorized\"}");
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang}), SageSalesPeriodRange()),
                  {makeStatus(SageMall::Naver, SageMallSalesState::Normal),
                   makeStatus(SageMall::Coupang, SageMallSalesState::Normal), cafe24,
                   makeStatus(SageMall::Kurly, SageMallSalesState::Unlinked)});

    QCOMPARE(cellText(model, 2, SageMallSalesColumn::Value), QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(shownText(model.index(2, static_cast<int>(SageMallSalesColumn::Value)).data(Qt::ToolTipRole).toString()),
             QStringLiteral("인증 만료 (HTTP 401)"));
    QVERIFY(model.index(3, static_cast<int>(SageMallSalesColumn::Value)).data(Qt::ToolTipRole).toString().isEmpty());
    QVERIFY(model.index(0, static_cast<int>(SageMallSalesColumn::Value)).data(Qt::ToolTipRole).toString().isEmpty());
}

void SageMallSalesTableModelTest::errorRowToolTipShowsHtmlLikeCauseAsText()
{
    SageMallSalesStatusDto cafe24 =
        makeStatus(SageMall::Cafe24, SageMallSalesState::Error, QStringLiteral("<b>연결</b> 실패 (HTTP 502)"));
    cafe24.m_errorServerResponse = QStringLiteral("<html><body>502</body></html>");
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang}), SageSalesPeriodRange()),
                  {makeStatus(SageMall::Naver, SageMallSalesState::Normal),
                   makeStatus(SageMall::Coupang, SageMallSalesState::Normal), cafe24,
                   makeStatus(SageMall::Kurly, SageMallSalesState::Unlinked)});
    const QString toolTip =
        model.index(2, static_cast<int>(SageMallSalesColumn::Value)).data(Qt::ToolTipRole).toString();

    QVERIFY(Qt::mightBeRichText(toolTip));
    QCOMPARE(shownText(toolTip), QStringLiteral("<b>연결</b> 실패 (HTTP 502)"));
}

void SageMallSalesTableModelTest::unlinkedRowShowsSettingsPathAndFolderAction()
{
    const QString filePath = QStringLiteral("/home/sage/.local/share/Sage/SageRemy/sageremy.ini");
    SageMallSalesTableModel model;
    model.setSettingsFilePath(filePath);
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Cafe24, SageMall::Kurly}),
                                   SageSalesPeriodRange()),
                  statusesOf(SageMallSalesState::Normal, SageMallSalesState::Unlinked, SageMallSalesState::Normal,
                             SageMallSalesState::Normal));

    QCOMPARE(cellText(model, 3, SageMallSalesColumn::Mall), QStringLiteral("쿠팡 윙"));
    QCOMPARE(cellText(model, 3, SageMallSalesColumn::Value), QStringLiteral("연동 정보 없음"));
    QCOMPARE(cellRole(model, 3, SageMallSalesColumn::Value, SageMallSalesRole::Detail).toString(),
             QStringLiteral("%1 의 [coupang] 항목에 연동 정보를 등록한 뒤 새로고침")
                 .arg(QDir::toNativeSeparators(filePath)));
    QCOMPARE(cellRole(model, 3, SageMallSalesColumn::Value, SageMallSalesRole::HasFolderAction).toBool(), true);
    QCOMPARE(cellRole(model, 3, SageMallSalesColumn::Share, SageMallSalesRole::HasFolderAction).toBool(), false);
    QCOMPARE(cellRole(model, 3, SageMallSalesColumn::Value, SageMallSalesRole::HasErrorDetailAction).toBool(), false);
    QCOMPARE(cellText(model, 3, SageMallSalesColumn::State), QStringLiteral("미연동"));
    QCOMPARE(cellText(model, 0, SageMallSalesColumn::Share), QStringLiteral("81.0%"));
    QCOMPARE(model.noteText(), QStringLiteral("쿠팡 윙 제외 — 합계 · 비중 · 순위는 3곳 기준"));
    QCOMPARE(totalText(model.totalCells(), SageMallSalesColumn::Value), QStringLiteral("773,323,018"));
}

void SageMallSalesTableModelTest::notProvidedRowExplainsMetric()
{
    SageMallSalesTableModel model;
    model.setData(
        SageSalesSummary(SageSalesMetric::Visitors, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    QCOMPARE(cellText(model, 3, SageMallSalesColumn::Value), QStringLiteral("해당 지표 없음"));
    QCOMPARE(cellRole(model, 3, SageMallSalesColumn::Value, SageMallSalesRole::Detail).toString(),
             QStringLiteral("마켓컬리 API는 방문고객수를 제공하지 않습니다"));
    QCOMPARE(cellText(model, 0, SageMallSalesColumn::Value), QStringLiteral("467,533"));

    model.setData(
        SageSalesSummary(SageSalesMetric::ConversionRate, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Normal,
                   SageMallSalesState::NotProvided));
    QCOMPARE(cellRole(model, 3, SageMallSalesColumn::Value, SageMallSalesRole::Detail).toString(),
             QStringLiteral("마켓컬리 API가 방문고객수를 제공하지 않아 계산할 수 없습니다"));
    QCOMPARE(cellText(model, 3, SageMallSalesColumn::State), QStringLiteral("미제공"));
}

void SageMallSalesTableModelTest::loadingRowShowsDashes()
{
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::Loading));

    QCOMPARE(rowTexts(model, 0), QStringList({QStringLiteral("—"), QStringLiteral("네이버 스마트스토어"),
                                              QStringLiteral("—"), QStringLiteral("—"), QStringLiteral("—"),
                                              QStringLiteral("—"), QStringLiteral("불러오는 중")}));
    QCOMPARE(cellRole(model, 0, SageMallSalesColumn::Value, SageMallSalesRole::IsMessage).toBool(), false);
    QCOMPARE(cellRole(model, 0, SageMallSalesColumn::Value, SageMallSalesRole::HasData).toBool(), false);
}

void SageMallSalesTableModelTest::emptyRangeRowShowsDashesAndBadge()
{
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::EmptyRange));

    QCOMPARE(rowTexts(model, 0),
             QStringList({QStringLiteral("—"), QStringLiteral("네이버 스마트스토어"), QStringLiteral("—"),
                          QStringLiteral("—"), QStringLiteral("—"), QStringLiteral("—"), QStringLiteral("범위 없음")}));
    QCOMPARE(cellRole(model, 0, SageMallSalesColumn::Value, SageMallSalesRole::IsMessage).toBool(), false);
    QCOMPARE(cellRole(model, 0, SageMallSalesColumn::State, SageMallSalesRole::State).value<SageMallSalesState>(),
             SageMallSalesState::EmptyRange);
}

void SageMallSalesTableModelTest::refreshingRowKeepsValuesAndMutesTotal()
{
    SageMallSalesTableModel model;
    model.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal, SageMallSalesState::Refreshing,
                   SageMallSalesState::Refreshing));
    const QList<SageResultTotalCell> cells = model.totalCells();

    QCOMPARE(rowTexts(model, 2),
             QStringList({QStringLiteral("3"), QStringLiteral("CAFE24 자사몰"), QStringLiteral("90,918,572"),
                          QStringLiteral("7.9%"), QStringLiteral("101,675,507"), QStringLiteral("▼ 10.6%"),
                          QStringLiteral("불러오는 중")}));
    QCOMPARE(cellRole(model, 2, SageMallSalesColumn::State, SageMallSalesRole::State).value<SageMallSalesState>(),
             SageMallSalesState::Refreshing);
    QCOMPARE(totalRole(cells, SageMallSalesColumn::Value), SageResultTotalRole::Muted);
    QCOMPARE(totalRole(cells, SageMallSalesColumn::Delta), SageResultTotalRole::Muted);
}

void SageMallSalesTableModelTest::noNormalMallClearsNoteAndTotal()
{
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::Error, QStringLiteral("네트워크 연결 실패")));
    const QList<SageResultTotalCell> cells = model.totalCells();

    QCOMPARE(model.noteText(), QString());
    QCOMPARE(totalText(cells, SageMallSalesColumn::Mall), QStringLiteral("합계 · 0곳"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Value), QStringLiteral("—"));
    QCOMPARE(totalRole(cells, SageMallSalesColumn::Value), SageResultTotalRole::Muted);
    QCOMPARE(totalText(cells, SageMallSalesColumn::Share), QStringLiteral("—"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Previous), QStringLiteral("—"));
    QCOMPARE(totalText(cells, SageMallSalesColumn::Delta), QString());
}

void SageMallSalesTableModelTest::noteNamesExcludedMalls()
{
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Kurly}), SageSalesPeriodRange()),
                  statusesOf(SageMallSalesState::Normal, SageMallSalesState::Unlinked, SageMallSalesState::Error,
                             SageMallSalesState::Normal));

    QCOMPARE(model.noteText(), QStringLiteral("쿠팡 윙 · CAFE24 제외 — 합계 · 비중 · 순위는 2곳 기준"));
    QCOMPARE(totalText(model.totalCells(), SageMallSalesColumn::Value), QStringLiteral("682,404,446"));
}

void SageMallSalesTableModelTest::dataResetsModel()
{
    SageMallSalesTableModel model;
    QSignalSpy resetSpy(&model, &SageMallSalesTableModel::modelReset);
    model.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    model.setSettingsFilePath(QStringLiteral("D:/sage/sageremy.ini"));

    QCOMPARE(resetSpy.count(), 2);
}

void SageMallSalesTableModelTest::rocketGrowthErrorRowPutsReasonFirst()
{
    SageMallSalesStatusDto coupang =
        makeStatus(SageMall::Coupang, SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    coupang.m_errorKind = SageMallErrorKind::RocketGrowth;
    coupang.m_lastSuccess = QDateTime(QDate(2026, 11, 16), QTime(9, 5), kstTimeZone());
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Cafe24, SageMall::Kurly}),
                                   SageSalesPeriodRange()),
                  {makeStatus(SageMall::Naver, SageMallSalesState::Normal), coupang,
                   makeStatus(SageMall::Cafe24, SageMallSalesState::Normal),
                   makeStatus(SageMall::Kurly, SageMallSalesState::Normal)});

    QCOMPARE(cellText(model, 3, SageMallSalesColumn::Mall), QStringLiteral("쿠팡 윙"));
    QCOMPARE(cellText(model, 3, SageMallSalesColumn::Value), QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(cellText(model, 3, SageMallSalesColumn::State), QStringLiteral("로켓그로스 오류"));
    QCOMPARE(cellRole(model, 3, SageMallSalesColumn::Value, SageMallSalesRole::DetailForms).toStringList(),
             QStringList({QStringLiteral("로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다 · 마지막 성공 11.16 09:05 · "
                                         "새로고침하면 다시 요청합니다"),
                          QStringLiteral("로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다 · 마지막 성공 11.16 09:05"),
                          QStringLiteral("로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다")}));
    QCOMPARE(cellRole(model, 3, SageMallSalesColumn::Value, SageMallSalesRole::Detail).toString(),
             QStringLiteral("로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다 · 마지막 성공 11.16 09:05 · "
                            "새로고침하면 다시 요청합니다"));
    QVERIFY(cellRole(model, 0, SageMallSalesColumn::Value, SageMallSalesRole::DetailForms).toStringList().isEmpty());
}

void SageMallSalesTableModelTest::rocketGrowthErrorRowWithoutLastSuccessEndsWithReasonOnly()
{
    QList<SageMallSalesStatusDto> statuses =
        allStatuses(SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    statuses[1].m_errorKind = SageMallErrorKind::RocketGrowth;
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()), statuses);

    QCOMPARE(
        cellRole(model, 1, SageMallSalesColumn::Value, SageMallSalesRole::DetailForms).toStringList(),
        QStringList({QStringLiteral("로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다 · 새로고침하면 다시 요청합니다"),
                     QStringLiteral("로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다")}));
    QCOMPARE(cellRole(model, 0, SageMallSalesColumn::Value, SageMallSalesRole::DetailForms).toStringList(),
             QStringList({QStringLiteral("새로고침하면 다시 요청합니다")}));
}

void SageMallSalesTableModelTest::refundUndeductedNoteFollowsOtherNote()
{
    QList<SageMallSalesStatusDto> statuses = statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal,
                                                        SageMallSalesState::Normal, SageMallSalesState::Normal);
    statuses[1].m_canDeductAllRefunds = false;
    SageMallSalesTableModel model;
    model.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statuses);
    QCOMPARE(model.noteText(),
             QStringLiteral("금액은 원 단위 전체 표기 · 쿠팡 로켓그로스 몫은 취소 · 반품 차감 전 금액"));

    statuses[2] = makeStatus(SageMall::Cafe24, SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang, SageMall::Kurly}),
                                   SageSalesPeriodRange()),
                  statuses);
    QCOMPARE(model.noteText(), QStringLiteral("CAFE24 제외 — 합계 · 비중 · 순위는 3곳 기준 · "
                                              "쿠팡 로켓그로스 몫은 취소 · 반품 차감 전 금액"));

    model.setData(SageSalesSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang, SageMall::Kurly}),
                                   SageSalesPeriodRange()),
                  statuses);
    QCOMPARE(model.noteText(), QStringLiteral("CAFE24 제외 — 합계 · 비중 · 순위는 3곳 기준 · "
                                              "쿠팡 로켓그로스 몫은 취소 · 반품 차감 전 금액"));

    statuses[2] = makeStatus(SageMall::Cafe24, SageMallSalesState::Normal);
    model.setData(SageSalesSummary(SageSalesMetric::AverageOrderValue, SageSalesBasis{}, designMonthSales(),
                                   SageSalesPeriodRange()),
                  statuses);
    QCOMPARE(model.noteText(), QStringLiteral("쿠팡 로켓그로스 몫은 취소 · 반품 차감 전 금액"));
}

void SageMallSalesTableModelTest::refundUndeductedNoteIsHiddenWhenNotApplicable()
{
    QList<SageMallSalesStatusDto> statuses = statusesOf(SageMallSalesState::Normal, SageMallSalesState::Normal,
                                                        SageMallSalesState::Normal, SageMallSalesState::Normal);
    statuses[1].m_canDeductAllRefunds = false;
    SageSalesBasis refundIncluded;
    refundIncluded.m_isRefundDeducted = false;
    SageMallSalesTableModel model;
    model.setData(
        SageSalesSummary(SageSalesMetric::Revenue, refundIncluded, designMonthSales(), SageSalesPeriodRange()),
        statuses);
    QCOMPARE(model.noteText(), QStringLiteral("금액은 원 단위 전체 표기"));

    QList<SageMallSalesStatusDto> rocketGrowthErrorStatuses = statuses;
    rocketGrowthErrorStatuses[1] =
        makeStatus(SageMall::Coupang, SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    rocketGrowthErrorStatuses[1].m_errorKind = SageMallErrorKind::RocketGrowth;
    rocketGrowthErrorStatuses[1].m_canDeductAllRefunds = false;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Cafe24, SageMall::Kurly}),
                                   SageSalesPeriodRange()),
                  rocketGrowthErrorStatuses);
    QCOMPARE(model.noteText(), QStringLiteral("쿠팡 윙 제외 — 합계 · 비중 · 순위는 3곳 기준"));

    QList<SageMallSalesStatusDto> unlinkedStatuses = statuses;
    unlinkedStatuses[1] = makeStatus(SageMall::Coupang, SageMallSalesState::Unlinked);
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Cafe24, SageMall::Kurly}),
                                   SageSalesPeriodRange()),
                  unlinkedStatuses);
    QCOMPARE(model.noteText(), QStringLiteral("쿠팡 윙 제외 — 합계 · 비중 · 순위는 3곳 기준"));

    statuses[1].m_canDeductAllRefunds = true;
    model.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        statuses);
    QCOMPARE(model.noteText(), QStringLiteral("금액은 원 단위 전체 표기"));
}

QTEST_GUILESS_MAIN(SageMallSalesTableModelTest)

#include "SageMallSalesTableModelTest.moc"
