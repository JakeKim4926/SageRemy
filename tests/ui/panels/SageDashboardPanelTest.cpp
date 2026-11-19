#include "ui/panels/SageDashboardPanel.h"

#include "SageTestDashboardSales.h"
#include "SageTestDashboardSources.h"
#include "SageTestModalDriver.h"
#include "SageTestToolTip.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesRequest.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/dashboard/SageDashboardController.h"
#include "ui/dialogs/SageMallErrorDetailDlg.h"
#include "ui/models/SageMallSalesTableModel.h"
#include "ui/models/SageResultTotalCell.h"
#include "ui/panels/SageMallSalesTablePanel.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageFilterPillBar.h"
#include "ui/widgets/SageHourRangePopup.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageMallCompareCard.h"
#include "ui/widgets/SageMallErrorList.h"
#include "ui/widgets/SagePeriodField.h"
#include "ui/widgets/SageSalesKpiStrip.h"
#include "ui/widgets/SageSalesPeriodBar.h"
#include "ui/widgets/SageSalesTrendCard.h"
#include "ui/widgets/SageSalesTrendChart.h"
#include "ui/widgets/SageTableView.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QList>
#include <QModelIndex>
#include <QObject>
#include <QPoint>
#include <QPointF>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QThreadPool>
#include <QTime>
#include <QUrl>
#include <QVariant>
#include <QtGlobal>

#include <optional>

namespace {

const QDateTime SAGE_TEST_NOW(QDate(2026, 10, 7), QTime(14, 32), kstTimeZone());

}

class SageDashboardPanelTest : public QObject
{
    Q_OBJECT

public slots:
    void onFileUrlOpened(const QUrl& url);

private slots:
    void initTestCase();
    void cleanup();
    void assemblesWidgetsInDesignLayout();
    void firstLoadShowsCaptionAndBusyRefreshButton();
    void noLinkedMallKeepsRefreshButtonEnabled();
    void refreshKeepsValuesAsRefreshing();
    void periodChangeShowsRefetchCaptionAndClearsValues();
    void emptyRangeShowsCurrentTimeInCompareCard();
    void refreshRenewsCurrentTimeRange();
    void refreshOnNextDayClearsValuesAndRefetches();
    void refreshAfterEmptyRangeRequestsNextMinute();
    void refreshKeepsWholeHourRange();
    void openFolderRequestOpensSettingsFolder();
    void salesBasisChangeRecalculatesWithoutRequest();
    void failureShowsOnlyShortCauseInKpiCompareCardAndTable();
    void tableDetailRequestOpensErrorDetailWithThatMall();
    void errorDetailIsNotOpenedWithoutErrorMall();
    void errorDetailOpenedDuringFirstLoadUsesControllerNow();
    void todayVisitorsShowCompletedHoursInEveryPlace();
    void todayVisitorsInFirstHourShowDashDelta();

private:
    static SageLabel* syncLabel(SageDashboardPanel& panel);
    static SageButton* refreshButton(SageDashboardPanel& panel);

private:
    QUrl m_openedUrl{};
    SageTestMallSalesStore m_mallSalesStore{};
    QThreadPool m_mallRequestPool{};
};

void SageDashboardPanelTest::onFileUrlOpened(const QUrl& url)
{
    m_openedUrl = url;
}

void SageDashboardPanelTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
    m_mallRequestPool.setMaxThreadCount(8);
}

void SageDashboardPanelTest::cleanup()
{
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

SageLabel* SageDashboardPanelTest::syncLabel(SageDashboardPanel& panel)
{
    return panel.findChild<SageLabel*>(QString(), Qt::FindDirectChildrenOnly);
}

SageButton* SageDashboardPanelTest::refreshButton(SageDashboardPanel& panel)
{
    return panel.findChild<SageButton*>(QString(), Qt::FindDirectChildrenOnly);
}

void SageDashboardPanelTest::assemblesWidgetsInDesignLayout()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    SageDashboardPanel panel(controller);
    panel.resize(1219, 779);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    QTRY_VERIFY(!controller.isBusy());
    QCoreApplication::processEvents();
    const QRect periodBarRect = panel.findChild<SageSalesPeriodBar*>()->geometry();
    const QRect syncLabelRect = syncLabel(panel)->geometry();
    const QRect refreshButtonRect = refreshButton(panel)->geometry();

    QCOMPARE(periodBarRect.topLeft(), QPoint(24, 20));
    QCOMPARE(periodBarRect.height(), 32);
    QCOMPARE(syncLabelRect.left() - periodBarRect.right() - 1, 12);
    QCOMPARE(refreshButtonRect.left() - syncLabelRect.right() - 1, 12);
    QCOMPARE(refreshButtonRect.right(), 1194);
    QCOMPARE(refreshButtonRect.height(), 32);
    const int refreshTextWidth = refreshButton(panel)->fontMetrics().horizontalAdvance(QStringLiteral("새로고침"));
    QCOMPARE(refreshButtonRect.width(), qMax(96, 1 + 12 + 15 + 6 + refreshTextWidth + 12 + 1));
    QCOMPARE(panel.findChild<SageSalesKpiStrip*>()->geometry(), QRect(24, 68, 1171, 96));
    QCOMPARE(panel.findChild<SageSalesTrendCard*>()->geometry(), QRect(24, 180, 833, 312));
    QCOMPARE(panel.findChild<SageMallCompareCard*>()->geometry(), QRect(873, 180, 322, 312));
    QCOMPARE(panel.findChild<SageMallSalesTablePanel*>()->geometry(), QRect(24, 508, 1171, 251));
    QCOMPARE(syncLabel(panel)->text(), QStringLiteral("마지막 동기화 2026.10.07 14:32"));
    QVERIFY(refreshButton(panel)->isEnabled());
    QCOMPARE(refreshButton(panel)->text(), QStringLiteral("새로고침"));
}

void SageDashboardPanelTest::firstLoadShowsCaptionAndBusyRefreshButton()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setAllBehaviors(SageTestFetchBehavior::WaitForCancel);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);

    QCOMPARE(syncLabel(panel)->text(), QStringLiteral("처음 데이터를 받는 중…"));
    QVERIFY(!refreshButton(panel)->isEnabled());
    QCOMPARE(refreshButton(panel)->text(), QStringLiteral("새로고침 중"));
    const QList<SageSalesKpiCell>& cells = panel.findChild<SageSalesKpiStrip*>()->cells();
    QCOMPARE(cells.size(), 5);
    QVERIFY(cells.at(1).m_hasBadge);
    QCOMPARE(cells.at(1).m_badgeState, SageMallSalesState::Loading);

    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardPanelTest::noLinkedMallKeepsRefreshButtonEnabled()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Naver, SageMall::Coupang, SageMall::Cafe24, SageMall::Kurly});
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);

    QCOMPARE(syncLabel(panel)->text(), QStringLiteral("연동된 쇼핑몰 없음"));
    QVERIFY(refreshButton(panel)->isEnabled());
    QCOMPARE(refreshButton(panel)->text(), QStringLiteral("새로고침"));

    settings.setUnlinkedMalls({});
    refreshButton(panel)->click();

    QTRY_COMPARE(source.requests().size(), 4);
    QTRY_VERIFY(!controller.isBusy());
}

void SageDashboardPanelTest::refreshKeepsValuesAsRefreshing()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::WaitForCancel);
    source.setBehavior(SageMall::Kurly, SageTestFetchBehavior::WaitForCancel);

    refreshButton(panel)->click();

    QCOMPARE(syncLabel(panel)->text(), QStringLiteral("동기화 중…"));
    QVERIFY(!refreshButton(panel)->isEnabled());
    QCOMPARE(refreshButton(panel)->text(), QStringLiteral("새로고침 중"));
    QTRY_COMPARE(controller.statuses().at(0).m_state, SageMallSalesState::Normal);
    QTRY_COMPARE(controller.statuses().at(1).m_state, SageMallSalesState::Normal);
    const QList<SageSalesKpiCell>& cells = panel.findChild<SageSalesKpiStrip*>()->cells();
    QCOMPARE(cells.at(1).m_tag, QString());
    QCOMPARE(cells.at(3).m_tag, QStringLiteral("갱신 중"));
    QCOMPARE(cells.at(3).m_valueColor, QColor(122, 112, 100));
    for (const SageMallCompareRow& row : panel.findChild<SageMallCompareCard*>()->rows()) {
        const bool isRefreshing = row.m_mall == SageMall::Cafe24 || row.m_mall == SageMall::Kurly;
        QCOMPARE(row.m_barColor, isRefreshing ? QColor(220, 214, 205) : row.m_markerColor);
    }

    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardPanelTest::periodChangeShowsRefetchCaptionAndClearsValues()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    source.setAllBehaviors(SageTestFetchBehavior::WaitForCancel);

    emit panel.findChild<SageSalesPeriodBar*>()->pillBar().pillClicked(1);

    QCOMPARE(syncLabel(panel)->text(), QStringLiteral("기간 변경 — 다시 받는 중…"));
    QVERIFY(!refreshButton(panel)->isEnabled());
    for (const SageMallCompareRow& row : panel.findChild<SageMallCompareCard*>()->rows()) {
        QVERIFY(!row.m_hasBar);
        QCOMPARE(row.m_value, QStringLiteral("—"));
    }
    QTRY_COMPARE(source.requests().size(), 8);
    QCOMPARE(source.requests().constLast().m_range.dayCount(), 7);

    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardPanelTest::emptyRangeShowsCurrentTimeInCompareCard()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Coupang});
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    SageSalesPeriodBar* periodBar = panel.findChild<SageSalesPeriodBar*>();
    const SageMallCompareCard* compareCard = panel.findChild<SageMallCompareCard*>();

    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(0, 0), kstTimeZone()));
    emit periodBar->pillBar().pillClicked(0);

    QCOMPARE(compareCard->rows().at(0).m_status, QStringLiteral("범위 없음 · 00:00 ~ 00:00 · 요청 안 함"));
    QCOMPARE(compareCard->rows().at(1).m_status, QStringLiteral("미연동 · 설정 파일에 연동 정보 없음"));
    QCOMPARE(controller.statusText(), QStringLiteral("오늘 00:00 ~ 00:00 · 범위가 비어 있어 요청하지 않음"));

    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(14, 0), kstTimeZone()));
    emit periodBar->hourRangePopup().rangeAccepted(QTime(14, 0), QTime(14, 0), true);

    QCOMPARE(compareCard->rows().at(0).m_status, QStringLiteral("범위 없음 · 14:00 ~ 14:00 · 요청 안 함"));
    QCOMPARE(controller.statusText(), QStringLiteral("오늘 14:00 ~ 14:00 · 범위가 비어 있어 요청하지 않음"));
    QCOMPARE(source.requests().size(), 3);
}

void SageDashboardPanelTest::refreshRenewsCurrentTimeRange()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    SageSalesPeriodBar* periodBar = panel.findChild<SageSalesPeriodBar*>();
    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(14, 32), kstTimeZone()));
    emit periodBar->pillBar().pillClicked(0);
    QTRY_VERIFY(!controller.isBusy());
    QCOMPARE(periodBar->periodField().text(), QStringLiteral("00:00 ~ 현재 14:32"));

    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(14, 40), kstTimeZone()));
    refreshButton(panel)->click();

    QCOMPARE(syncLabel(panel)->text(), QStringLiteral("동기화 중…"));
    QCOMPARE(periodBar->period(), SageSalesPeriod::Today);
    QCOMPARE(periodBar->periodRange().endTime(), QTime(14, 40));
    QCOMPARE(periodBar->periodField().text(), QStringLiteral("00:00 ~ 현재 14:40"));
    QCOMPARE(periodBar->caption(), QStringLiteral("비교: 어제 00:00 ~ 14:40"));
    QTRY_COMPARE(source.requests().size(), 12);
    QCOMPARE(source.requests().constLast().m_range.startTime(), QTime(0, 0));
    QCOMPARE(source.requests().constLast().m_range.endTime(), QTime(14, 40));
    QVERIFY(source.requests().constLast().m_range.isEndCurrentTime());
    QTRY_VERIFY(!controller.isBusy());
}

void SageDashboardPanelTest::refreshOnNextDayClearsValuesAndRefetches()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    SageSalesPeriodBar* periodBar = panel.findChild<SageSalesPeriodBar*>();
    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(14, 32), kstTimeZone()));
    emit periodBar->pillBar().pillClicked(0);
    QTRY_VERIFY(!controller.isBusy());
    source.setAllBehaviors(SageTestFetchBehavior::WaitForCancel);

    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 8), QTime(0, 5), kstTimeZone()));
    refreshButton(panel)->click();

    QCOMPARE(syncLabel(panel)->text(), QStringLiteral("기간 변경 — 다시 받는 중…"));
    QVERIFY(!refreshButton(panel)->isEnabled());
    QCOMPARE(periodBar->periodField().text(), QStringLiteral("00:00 ~ 현재 00:05"));
    for (const SageMallCompareRow& row : panel.findChild<SageMallCompareCard*>()->rows()) {
        QVERIFY(!row.m_hasBar);
        QCOMPARE(row.m_value, QStringLiteral("—"));
    }
    const QList<SageSalesKpiCell>& cells = panel.findChild<SageSalesKpiStrip*>()->cells();
    QVERIFY(cells.at(3).m_hasBadge);
    QCOMPARE(cells.at(3).m_badgeState, SageMallSalesState::Loading);
    QTRY_COMPARE(source.requests().size(), 12);
    QCOMPARE(source.requests().constLast().m_range.firstDate(), QDate(2026, 10, 8));
    QCOMPARE(source.requests().constLast().m_range.startTime(), QTime(0, 0));
    QCOMPARE(source.requests().constLast().m_range.endTime(), QTime(0, 5));

    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardPanelTest::refreshAfterEmptyRangeRequestsNextMinute()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    SageSalesPeriodBar* periodBar = panel.findChild<SageSalesPeriodBar*>();
    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(0, 0), kstTimeZone()));
    emit periodBar->pillBar().pillClicked(0);
    QCOMPARE(controller.statuses().at(0).m_state, SageMallSalesState::EmptyRange);
    QCOMPARE(source.requests().size(), 4);

    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(0, 1), kstTimeZone()));
    refreshButton(panel)->click();

    QCOMPARE(controller.statuses().at(0).m_state, SageMallSalesState::Loading);
    QCOMPARE(periodBar->periodField().text(), QStringLiteral("00:00 ~ 현재 00:01"));
    QCOMPARE(panel.findChild<SageMallCompareCard*>()->rows().at(0).m_value, QStringLiteral("—"));
    QTRY_COMPARE(source.requests().size(), 8);
    QCOMPARE(source.requests().constLast().m_range.endTime(), QTime(0, 1));
    QVERIFY(!source.requests().constLast().m_range.isEmpty());
    QTRY_VERIFY(!controller.isBusy());
    QCOMPARE(controller.statuses().at(0).m_state, SageMallSalesState::Normal);
}

void SageDashboardPanelTest::refreshKeepsWholeHourRange()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    SageSalesPeriodBar* periodBar = panel.findChild<SageSalesPeriodBar*>();
    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(14, 32), kstTimeZone()));
    emit periodBar->hourRangePopup().rangeAccepted(QTime(9, 0), QTime(13, 0), false);
    QTRY_VERIFY(!controller.isBusy());

    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(14, 40), kstTimeZone()));
    refreshButton(panel)->click();

    QCOMPARE(periodBar->periodField().text(), QStringLiteral("09:00 ~ 13:00"));
    QTRY_COMPARE(source.requests().size(), 12);
    QCOMPARE(source.requests().constLast().m_range.endTime(), QTime(13, 0));
    QVERIFY(!source.requests().constLast().m_range.isEndCurrentTime());
    QTRY_VERIFY(!controller.isBusy());
}

void SageDashboardPanelTest::openFolderRequestOpensSettingsFolder()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QDesktopServices::setUrlHandler(QStringLiteral("file"), this, "onFileUrlOpened");
    m_openedUrl.clear();

    emit panel.findChild<SageMallSalesTablePanel*>()->openSettingsFolderRequested();

    QDesktopServices::unsetUrlHandler(QStringLiteral("file"));
    QCOMPARE(m_openedUrl, QUrl::fromLocalFile(QStringLiteral("/settings/Sage/SageRemy")));
    QTRY_VERIFY(!controller.isBusy());
}

void SageDashboardPanelTest::salesBasisChangeRecalculatesWithoutRequest()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setShippingFeePerBin(3000.0);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    SageDashboardPanel panel(controller);
    panel.resize(1219, 779);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    QTRY_VERIFY(!controller.isBusy());
    QCoreApplication::processEvents();
    const SageSalesKpiStrip* kpiStrip = panel.findChild<SageSalesKpiStrip*>();
    const SageMallCompareCard* compareCard = panel.findChild<SageMallCompareCard*>();
    const SageSalesTrendChart* trendChart = panel.findChild<SageSalesTrendChart*>();
    const QAbstractItemModel* tableModel = panel.findChild<SageTableView*>()->model();
    const QModelIndex firstValueIndex = tableModel->index(0, static_cast<int>(SageMallSalesColumn::Value));
    const QString totalBefore = kpiStrip->cells().at(0).m_value;
    const QString compareBefore = compareCard->rows().at(0).m_value;
    const QList<QPointF> seriesBefore = trendChart->seriesPoints(SageMall::Naver);
    const QString tableBefore = tableModel->data(firstValueIndex).toString();
    const int requestCount = source.requests().size();
    SageSalesBasis basis;
    basis.m_isShippingFeeIncluded = true;

    controller.setSalesBasis(basis);

    QVERIFY(kpiStrip->cells().at(0).m_value != totalBefore);
    QVERIFY(compareCard->rows().at(0).m_value != compareBefore);
    QVERIFY(!seriesBefore.isEmpty());
    QVERIFY(trendChart->seriesPoints(SageMall::Naver) != seriesBefore);
    QVERIFY(tableModel->data(firstValueIndex).toString() != tableBefore);
    QCOMPARE(source.requests().size(), requestCount);

    controller.setSalesBasis(SageSalesBasis{});

    QCOMPARE(kpiStrip->cells().at(0).m_value, totalBefore);
    QCOMPARE(tableModel->data(firstValueIndex).toString(), tableBefore);
    QCOMPARE(source.requests().size(), requestCount);
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardPanelTest::failureShowsOnlyShortCauseInKpiCompareCardAndTable()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    source.setFailureCause(SageMall::Cafe24, QStringLiteral("연결 실패 (HTTP 500)"));
    source.setFailureServerResponse(SageMall::Cafe24, QStringLiteral("oops"));
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    const QString oneLineCause = QStringLiteral("연결 실패 (HTTP 500)");

    QCOMPARE(panel.findChild<SageSalesKpiStrip*>()->cells().at(3).m_sub, oneLineCause);
    QCOMPARE(panel.findChild<SageSalesKpiStrip*>()->cells().at(3).m_subToolTip, oneLineCause);
    QString compareStatus;
    for (const SageMallCompareRow& row : panel.findChild<SageMallCompareCard*>()->rows()) {
        if (row.m_mall == SageMall::Cafe24) {
            compareStatus = row.m_status;
        }
    }
    QCOMPARE(compareStatus, QStringLiteral("연동 오류 · ") + oneLineCause);
    const QAbstractItemModel* tableModel = panel.findChild<SageTableView*>()->model();
    QString tableCause;
    QString tableToolTip;
    for (int row = 0; row < tableModel->rowCount(); ++row) {
        const QModelIndex valueIndex = tableModel->index(row, static_cast<int>(SageMallSalesColumn::Value));
        if (tableModel->data(valueIndex, static_cast<int>(SageMallSalesRole::Mall)).value<SageMall>() ==
            SageMall::Cafe24) {
            tableCause = tableModel->data(valueIndex).toString();
            tableToolTip = tableModel->data(valueIndex, Qt::ToolTipRole).toString();
        }
    }
    QCOMPARE(tableCause, oneLineCause);
    QCOMPARE(SageTestToolTip::shownText(tableToolTip), oneLineCause);
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardPanelTest::tableDetailRequestOpensErrorDetailWithThatMall()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Naver, SageTestFetchBehavior::Fail);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    QCOMPARE(controller.errorReportTime(), SAGE_TEST_NOW);
    std::optional<SageMall> shownMall;
    int listedMallCount = 0;
    QString copiedText;
    SageTestModalDriver modalDriver([&shownMall, &listedMallCount, &copiedText](QDialog& dialog) {
        SageMallErrorDetailDlg* errorDetailDialog = qobject_cast<SageMallErrorDetailDlg*>(&dialog);
        if (errorDetailDialog != nullptr) {
            shownMall = errorDetailDialog->errorList().currentMall();
            listedMallCount = errorDetailDialog->errorList().itemCount();
            errorDetailDialog->copyButton().click();
            copiedText = QGuiApplication::clipboard()->text();
        }
        dialog.reject();
    });

    emit panel.findChild<SageMallSalesTablePanel*>()->errorDetailRequested(SageMall::Cafe24);

    QCOMPARE(modalDriver.titles(), QStringList({QStringLiteral("오류 상세 · 2곳")}));
    QCOMPARE(shownMall, std::optional<SageMall>(SageMall::Cafe24));
    QCOMPARE(listedMallCount, 2);
    QVERIFY2(copiedText.startsWith(QStringLiteral("SageRemy 오류 상세 · 2026.10.07 14:32 · 버전 ")),
             qPrintable(copiedText));
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardPanelTest::errorDetailOpenedDuringFirstLoadUsesControllerNow()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setAllBehaviors(SageTestFetchBehavior::WaitForCancel);
    source.setBehavior(SageMall::Naver, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    SageDashboardPanel panel(controller);
    QTRY_COMPARE(controller.errorStatuses().size(), 1);
    QVERIFY(controller.isBusy());
    QString copiedText;
    SageTestModalDriver modalDriver([&copiedText](QDialog& dialog) {
        SageMallErrorDetailDlg* errorDetailDialog = qobject_cast<SageMallErrorDetailDlg*>(&dialog);
        if (errorDetailDialog != nullptr) {
            errorDetailDialog->copyButton().click();
            copiedText = QGuiApplication::clipboard()->text();
        }
        dialog.reject();
    });

    emit panel.findChild<SageMallSalesTablePanel*>()->errorDetailRequested(SageMall::Naver);

    QCOMPARE(modalDriver.titles(), QStringList({QStringLiteral("오류 상세 · 1곳")}));
    QVERIFY2(copiedText.startsWith(QStringLiteral("SageRemy 오류 상세 · 2026.10.07 14:32 · 버전 ")),
             qPrintable(copiedText));
    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardPanelTest::errorDetailIsNotOpenedWithoutErrorMall()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    SageTestModalDriver modalDriver([](QDialog& dialog) { dialog.reject(); });

    panel.showErrorDetail(SageMall::Naver);
    QTest::qWait(50);

    QVERIFY(modalDriver.titles().isEmpty());
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardPanelTest::todayVisitorsShowCompletedHoursInEveryPlace()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setSalesList(SageTestDashboardSales::designTodaySales(14, 32));
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    SageSalesPeriodBar* periodBar = panel.findChild<SageSalesPeriodBar*>();
    periodBar->setFixedNow(SAGE_TEST_NOW);
    emit periodBar->pillBar().pillClicked(0);
    QTRY_VERIFY(!controller.isBusy());
    QCOMPARE(periodBar->caption(), QStringLiteral("비교: 어제 00:00 ~ 14:32"));

    controller.setMetric(SageSalesMetric::Visitors);

    const SageSalesKpiStrip* kpiStrip = panel.findChild<SageSalesKpiStrip*>();
    const SageMallCompareCard* compareCard = panel.findChild<SageMallCompareCard*>();
    const SageSalesTrendChart* trendChart = panel.findChild<SageSalesTrendChart*>();
    const QAbstractItemModel* tableModel = panel.findChild<SageTableView*>()->model();
    QCOMPARE(periodBar->caption(), QStringLiteral("방문자는 14:00까지 비교 · 1시간 단위"));
    QCOMPARE(kpiStrip->cells().at(0).m_sub, QStringLiteral("14:00까지 · 어제 대비"));
    QCOMPARE(tableModel->headerData(static_cast<int>(SageMallSalesColumn::Previous), Qt::Horizontal).toString(),
             QStringLiteral("어제 ~14:00"));

    const QList<SageMallSalesDto> salesList = controller.salesList();
    const SageSalesSummary expected(SageSalesMetric::Visitors, SageSalesBasis{}, salesList, periodBar->periodRange());
    QVERIFY(expected.total() !=
            SageSalesSummary(SageSalesMetric::Visitors, SageSalesBasis{}, salesList, SageSalesPeriodRange()).total());
    QCOMPARE(kpiStrip->cells().at(0).m_value,
             SageSalesFormatter::formatNumber(SageSalesMetric::Visitors, expected.total()));
    QCOMPARE(kpiStrip->cells().at(0).m_delta,
             SageSalesFormatter::formatDelta(SageSalesMetric::Visitors, expected.totalChange()));
    for (const SageSalesSummaryEntry& entry : expected.rankedEntries()) {
        const QString shownValue = SageSalesFormatter::formatNumber(SageSalesMetric::Visitors, entry.m_value);
        const qsizetype mallIndex = SAGE_MALLS.indexOf(entry.m_mall);
        QCOMPARE(kpiStrip->cells().at(mallIndex + 1).m_value, shownValue);
        for (const SageMallCompareRow& row : compareCard->rows()) {
            if (row.m_mall == entry.m_mall) {
                QCOMPARE(row.m_value, shownValue);
            }
        }
        for (int row = 0; row < tableModel->rowCount(); ++row) {
            const QModelIndex valueIndex = tableModel->index(row, static_cast<int>(SageMallSalesColumn::Value));
            if (tableModel->data(valueIndex, static_cast<int>(SageMallSalesRole::Mall)).value<SageMall>() !=
                entry.m_mall) {
                continue;
            }
            QCOMPARE(tableModel->data(valueIndex).toString(),
                     SageSalesFormatter::formatValue(SageSalesMetric::Visitors, entry.m_value));
            QCOMPARE(
                tableModel->data(tableModel->index(row, static_cast<int>(SageMallSalesColumn::Previous))).toString(),
                SageSalesFormatter::formatValue(SageSalesMetric::Visitors, entry.m_previousValue));
            QCOMPARE(tableModel->data(tableModel->index(row, static_cast<int>(SageMallSalesColumn::Delta))).toString(),
                     SageSalesFormatter::formatDelta(SageSalesMetric::Visitors, entry.m_change));
        }
        for (const SageMallSalesDto& sales : salesList) {
            if (sales.m_mall == entry.m_mall) {
                QCOMPARE(trendChart->seriesPoints(entry.m_mall).size(), sales.m_currentBins.size());
            }
        }
    }

    controller.setMetric(SageSalesMetric::Revenue);

    QCOMPARE(periodBar->caption(), QStringLiteral("비교: 어제 00:00 ~ 14:32"));
    QCOMPARE(kpiStrip->cells().at(0).m_sub, QStringLiteral("어제 같은 시간 대비"));
    QCOMPARE(tableModel->headerData(static_cast<int>(SageMallSalesColumn::Previous), Qt::Horizontal).toString(),
             QStringLiteral("어제 같은 시간"));
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardPanelTest::todayVisitorsInFirstHourShowDashDelta()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageDashboardPanel panel(controller);
    QTRY_VERIFY(!controller.isBusy());
    SageSalesPeriodBar* periodBar = panel.findChild<SageSalesPeriodBar*>();
    periodBar->setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(0, 30), kstTimeZone()));
    emit periodBar->pillBar().pillClicked(0);
    QTRY_VERIFY(!controller.isBusy());

    controller.setMetric(SageSalesMetric::Visitors);

    const SageSalesKpiStrip* kpiStrip = panel.findChild<SageSalesKpiStrip*>();
    const SageMallSalesTableModel* tableModel = panel.findChild<SageMallSalesTableModel*>();
    QCOMPARE(periodBar->caption(), QStringLiteral("비교: 어제 00:00 ~ 00:30"));
    QCOMPARE(kpiStrip->cells().at(0).m_sub, QStringLiteral("01:00부터 비교"));
    QCOMPARE(kpiStrip->cells().at(0).m_delta, QStringLiteral("—"));
    QCOMPARE(kpiStrip->cells().at(0).m_deltaColor, QColor(122, 112, 100));
    QCOMPARE(kpiStrip->cells().at(1).m_delta, QStringLiteral("—"));
    QCOMPARE(kpiStrip->cells().at(1).m_deltaColor, QColor(122, 112, 100));
    QCOMPARE(tableModel->headerData(static_cast<int>(SageMallSalesColumn::Previous), Qt::Horizontal).toString(),
             QStringLiteral("어제 같은 시간"));
    const QModelIndex deltaIndex = tableModel->index(0, static_cast<int>(SageMallSalesColumn::Delta));
    QCOMPARE(tableModel->data(deltaIndex).toString(), QStringLiteral("—"));
    QCOMPARE(tableModel->data(deltaIndex, static_cast<int>(SageMallSalesRole::DeltaDirection))
                 .value<SageSalesDeltaDirection>(),
             SageSalesDeltaDirection::NotCompared);
    QString totalDelta;
    SageResultTotalRole totalDeltaRole = SageResultTotalRole::Amount;
    const QList<SageResultTotalCell> totalCells = tableModel->totalCells();
    for (const SageResultTotalCell& cell : totalCells) {
        if (cell.m_column == static_cast<int>(SageMallSalesColumn::Delta)) {
            totalDelta = cell.m_text;
            totalDeltaRole = cell.m_role;
        }
    }
    QCOMPARE(totalDelta, QStringLiteral("—"));
    QCOMPARE(totalDeltaRole, SageResultTotalRole::Muted);
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

QTEST_MAIN(SageDashboardPanelTest)

#include "SageDashboardPanelTest.moc"
