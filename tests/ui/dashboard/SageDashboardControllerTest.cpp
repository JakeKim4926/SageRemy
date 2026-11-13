#include "ui/dashboard/SageDashboardController.h"

#include "SageTestDashboardSources.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesRequest.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QList>
#include <QObject>
#include <QSemaphore>
#include <QSignalSpy>
#include <QString>
#include <QTest>
#include <QThreadPool>
#include <QTime>

#include <algorithm>
#include <optional>

namespace {

const QDateTime SAGE_TEST_NOW(QDate(2026, 10, 7), QTime(14, 32));

SageSalesPeriodRange monthRange()
{
    return SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7));
}

SageSalesPeriodRange weekRange()
{
    return SageSalesPeriodRange::fromRecentDays(7, QDate(2026, 10, 7));
}

QList<SageMallSalesState> statesOf(const SageDashboardController& controller)
{
    QList<SageMallSalesState> states;
    const QList<SageMallSalesStatusDto> statuses = controller.statuses();
    for (const SageMallSalesStatusDto& status : statuses) {
        states.append(status.m_state);
    }
    return states;
}

QList<SageMall> mallsOf(const QList<SageMallSalesDto>& salesList)
{
    QList<SageMall> malls;
    for (const SageMallSalesDto& sales : salesList) {
        malls.append(sales.m_mall);
    }
    return malls;
}

}

class SageDashboardControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void firstLoadRequestsLinkedMallsOnly();
    void firstLoadCompletesWithDenominatorOfLinkedMalls();
    void failedMallShowsCauseAndLastSuccess();
    void successSavesLastSuccessTime();
    void refreshKeepsPreviousValuesAsRefreshing();
    void periodChangeClearsValuesAndDropsOldResults();
    void metricChangeRecalculatesWithoutRequest();
    void knownNotProvidedMallStaysNotProvidedOnErrorAndRefresh();
    void notProvidedIsUnknownBeforeFirstResponse();
    void emptyRangeSkipsRequests();
    void neverSyncedShowsNoLastSync();
    void noLinkedMallShowsNoLinkedMallWithoutRecordingSync();
    void noLinkedMallComesBeforeEmptyRange();
    void cancelRequestsLetsWaitingSourcesFinish();
    void mallRequestsRunOnMallRequestPool();
    void salesBasisStartsFromSettings();
    void salesBasisChangeSavesAndRecalculatesWithoutRequest();
    void sameSalesBasisIsIgnored();
    void salesBasisStaysWhenMetricChanges();
    void salesBasisSavesRunOnMallRequestPool();

private:
    static void waitUntilIdle(const SageDashboardController& controller);

private:
    QThreadPool m_mallRequestPool{};
};

void SageDashboardControllerTest::initTestCase()
{
    m_mallRequestPool.setMaxThreadCount(8);
}

void SageDashboardControllerTest::cleanup()
{
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardControllerTest::waitUntilIdle(const SageDashboardController& controller)
{
    QTRY_VERIFY_WITH_TIMEOUT(!controller.isBusy(), 5000);
}

void SageDashboardControllerTest::firstLoadRequestsLinkedMallsOnly()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Coupang});
    SageTestMallSalesSource source;
    source.setAllBehaviors(SageTestFetchBehavior::WaitForCancel);
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());

    QVERIFY(controller.isBusy());
    QCOMPARE(statesOf(controller),
             QList<SageMallSalesState>({SageMallSalesState::Loading, SageMallSalesState::Unlinked,
                                        SageMallSalesState::Loading, SageMallSalesState::Loading}));
    QCOMPARE(controller.statusText(), QStringLiteral("처음 데이터를 받는 중 — 0 / 3곳 완료"));
    QCOMPARE(controller.syncText(), QStringLiteral("처음 데이터를 받는 중…"));
    QTRY_COMPARE(source.requests().size(), 3);
    const QList<SageSalesRequest> requests = source.requests();
    for (const SageSalesRequest& request : requests) {
        QVERIFY(request.m_mall != SageMall::Coupang);
        QCOMPARE(request.m_range.firstDate(), QDate(2026, 9, 7));
    }

    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardControllerTest::firstLoadCompletesWithDenominatorOfLinkedMalls()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Coupang});
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    QSignalSpy statusSpy(&controller, &SageDashboardController::statusTextChanged);

    controller.start(monthRange());
    waitUntilIdle(controller);

    QCOMPARE(statesOf(controller), QList<SageMallSalesState>({SageMallSalesState::Normal, SageMallSalesState::Unlinked,
                                                              SageMallSalesState::Normal, SageMallSalesState::Normal}));
    QCOMPARE(mallsOf(controller.salesList()), QList<SageMall>({SageMall::Naver, SageMall::Cafe24, SageMall::Kurly}));
    QCOMPARE(controller.statusText(), QStringLiteral("동기화 완료 3 / 3곳 · 2026.10.07 14:32 · 쿠팡 윙 미연동 — "
                                                     "sageremy.ini에 연동 정보 필요"));
    QCOMPARE(controller.syncText(), QStringLiteral("마지막 동기화 2026.10.07 14:32"));
    QCOMPARE(statusSpy.last().at(0).toString(), controller.statusText());
}

void SageDashboardControllerTest::failedMallShowsCauseAndLastSuccess()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Coupang});
    settings.setLastSuccess(SageMall::Cafe24, QDateTime(QDate(2026, 10, 6), QTime(23, 10)));
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());
    waitUntilIdle(controller);

    const SageMallSalesStatusDto cafe24 = controller.statuses().at(2);
    QCOMPARE(cafe24.m_state, SageMallSalesState::Error);
    QCOMPARE(cafe24.m_errorCause, QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(cafe24.m_lastSuccess, std::optional<QDateTime>(QDateTime(QDate(2026, 10, 6), QTime(23, 10))));
    QCOMPARE(mallsOf(controller.salesList()), QList<SageMall>({SageMall::Naver, SageMall::Kurly}));
    QCOMPARE(controller.statusText(), QStringLiteral("동기화 완료 2 / 3곳 · 2026.10.07 14:32 · CAFE24 연동 오류 — "
                                                     "인증 만료 (HTTP 401) · 쿠팡 윙 미연동 — sageremy.ini에 "
                                                     "연동 정보 필요"));
}

void SageDashboardControllerTest::successSavesLastSuccessTime()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Kurly, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());
    waitUntilIdle(controller);

    QList<SageMall> savedMalls = settings.savedMalls();
    std::sort(savedMalls.begin(), savedMalls.end());
    QCOMPARE(savedMalls, QList<SageMall>({SageMall::Naver, SageMall::Coupang, SageMall::Cafe24}));
    QCOMPARE(settings.lastSuccess(SageMall::Naver), std::optional<QDateTime>(SAGE_TEST_NOW));
    QCOMPARE(settings.lastSuccess(SageMall::Kurly), std::optional<QDateTime>());
    QCOMPARE(controller.statuses().at(0).m_lastSuccess, std::optional<QDateTime>(SAGE_TEST_NOW));
}

void SageDashboardControllerTest::refreshKeepsPreviousValuesAsRefreshing()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::WaitForCancel);
    source.setBehavior(SageMall::Kurly, SageTestFetchBehavior::WaitForCancel);

    controller.refresh(monthRange());

    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Refreshing));
    QCOMPARE(controller.syncText(), QStringLiteral("동기화 중…"));
    QTRY_COMPARE(statesOf(controller),
                 QList<SageMallSalesState>({SageMallSalesState::Normal, SageMallSalesState::Normal,
                                            SageMallSalesState::Refreshing, SageMallSalesState::Refreshing}));
    QCOMPARE(controller.salesList().size(), 4);
    QCOMPARE(controller.statusText(), QStringLiteral("동기화 중 — 2 / 4곳 완료"));
    QVERIFY(controller.isBusy());

    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardControllerTest::periodChangeClearsValuesAndDropsOldResults()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    source.setAllBehaviors(SageTestFetchBehavior::WaitForCancel);
    controller.changePeriod(weekRange());
    QTRY_COMPARE(source.requests().size(), 8);
    source.setAllBehaviors(SageTestFetchBehavior::Succeed);

    controller.changePeriod(monthRange());

    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Loading));
    QVERIFY(controller.salesList().isEmpty());
    QCOMPARE(controller.statusText(), QStringLiteral("기간을 바꿔 다시 받는 중 — 0 / 4곳 완료"));
    QCOMPARE(controller.syncText(), QStringLiteral("기간 변경 — 다시 받는 중…"));
    waitUntilIdle(controller);
    QVERIFY(m_mallRequestPool.waitForDone(5000));
    QCoreApplication::processEvents();
    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Normal));
    QCOMPARE(controller.statusText(), QStringLiteral("동기화 완료 4 / 4곳 · 2026.10.07 14:32"));
}

void SageDashboardControllerTest::metricChangeRecalculatesWithoutRequest()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    QSignalSpy stateSpy(&controller, &SageDashboardController::stateChanged);

    controller.setMetric(SageSalesMetric::Visitors);

    QCOMPARE(stateSpy.count(), 1);
    QCOMPARE(controller.metric(), SageSalesMetric::Visitors);
    QCOMPARE(source.requests().size(), 4);
    QCOMPARE(statesOf(controller),
             QList<SageMallSalesState>({SageMallSalesState::Normal, SageMallSalesState::Normal,
                                        SageMallSalesState::Normal, SageMallSalesState::NotProvided}));
}

void SageDashboardControllerTest::knownNotProvidedMallStaysNotProvidedOnErrorAndRefresh()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    controller.setMetric(SageSalesMetric::Visitors);
    source.setBehavior(SageMall::Kurly, SageTestFetchBehavior::Fail);

    controller.refresh(monthRange());
    waitUntilIdle(controller);

    QCOMPARE(controller.statuses().at(3).m_state, SageMallSalesState::NotProvided);
    source.setBehavior(SageMall::Kurly, SageTestFetchBehavior::WaitForCancel);

    controller.refresh(monthRange());

    QCOMPARE(controller.statuses().at(3).m_state, SageMallSalesState::NotProvided);
    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardControllerTest::notProvidedIsUnknownBeforeFirstResponse()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Kurly, SageTestFetchBehavior::WaitForCancel);
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.setMetric(SageSalesMetric::Visitors);

    controller.start(monthRange());

    QCOMPARE(controller.statuses().at(3).m_state, SageMallSalesState::Loading);
    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardControllerTest::emptyRangeSkipsRequests()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Coupang});
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);

    controller.changePeriod(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(14, 0), QTime(14, 0)));

    QVERIFY(!controller.isBusy());
    QCOMPARE(source.requests().size(), 3);
    QCOMPARE(statesOf(controller),
             QList<SageMallSalesState>({SageMallSalesState::EmptyRange, SageMallSalesState::Unlinked,
                                        SageMallSalesState::EmptyRange, SageMallSalesState::EmptyRange}));
    QVERIFY(controller.salesList().isEmpty());
    QCOMPARE(controller.statusText(), QStringLiteral("오늘 14:00 ~ 14:00 · 범위가 비어 있어 요청하지 않음"));
    QCOMPARE(controller.syncText(), QStringLiteral("마지막 동기화 2026.10.07 14:32"));
}

void SageDashboardControllerTest::neverSyncedShowsNoLastSync()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(14, 0), QTime(14, 0)));

    QVERIFY(!controller.isBusy());
    QVERIFY(source.requests().isEmpty());
    QCOMPARE(controller.syncText(), QStringLiteral("마지막 동기화 없음"));
}

void SageDashboardControllerTest::noLinkedMallShowsNoLinkedMallWithoutRecordingSync()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Naver, SageMall::Coupang, SageMall::Cafe24, SageMall::Kurly});
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());

    QVERIFY(!controller.isBusy());
    QVERIFY(source.requests().isEmpty());
    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Unlinked));
    QCOMPARE(controller.syncText(), QStringLiteral("연동된 쇼핑몰 없음"));
    QCOMPARE(controller.statusText(), QStringLiteral("연동된 쇼핑몰 없음 — sageremy.ini에 연동 정보 필요"));

    settings.setUnlinkedMalls({});
    controller.changePeriod(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(14, 0), QTime(14, 0)));

    QCOMPARE(controller.syncText(), QStringLiteral("마지막 동기화 없음"));
}

void SageDashboardControllerTest::noLinkedMallComesBeforeEmptyRange()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Naver, SageMall::Coupang, SageMall::Cafe24, SageMall::Kurly});
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(14, 0), QTime(14, 0)));

    QVERIFY(source.requests().isEmpty());
    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Unlinked));
    QCOMPARE(controller.syncText(), QStringLiteral("연동된 쇼핑몰 없음"));
    QCOMPARE(controller.statusText(), QStringLiteral("연동된 쇼핑몰 없음 — sageremy.ini에 연동 정보 필요"));
}

void SageDashboardControllerTest::cancelRequestsLetsWaitingSourcesFinish()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setAllBehaviors(SageTestFetchBehavior::WaitForCancel);
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.start(monthRange());
    QTRY_COMPARE(source.requests().size(), 4);

    controller.cancelRequests();

    QVERIFY(m_mallRequestPool.waitForDone(5000));
    QCoreApplication::processEvents();
    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Loading));
}

void SageDashboardControllerTest::mallRequestsRunOnMallRequestPool()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setAllBehaviors(SageTestFetchBehavior::WaitForCancel);
    SageDashboardController controller(source, settings, m_mallRequestPool);

    controller.start(monthRange());

    QTRY_COMPARE(source.requests().size(), 4);
    QCOMPARE(m_mallRequestPool.activeThreadCount(), 4);
    QCOMPARE(QThreadPool::globalInstance()->activeThreadCount(), 0);
    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardControllerTest::salesBasisStartsFromSettings()
{
    SageTestMallSettingsRepository settings;
    SageSalesBasis savedBasis;
    savedBasis.m_isRefundDeducted = false;
    savedBasis.m_isShippingFeeIncluded = true;
    settings.setSalesBasis(savedBasis);
    SageTestMallSalesSource source;

    const SageDashboardController controller(source, settings, m_mallRequestPool);

    QCOMPARE(controller.salesBasis().m_isRefundDeducted, false);
    QCOMPARE(controller.salesBasis().m_isShippingFeeIncluded, true);
    QCOMPARE(settings.salesBasisSaveCount(), 0);
}

void SageDashboardControllerTest::salesBasisChangeSavesAndRecalculatesWithoutRequest()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    QSignalSpy stateSpy(&controller, &SageDashboardController::stateChanged);
    SageSalesBasis basis;
    basis.m_isRefundDeducted = false;
    basis.m_isShippingFeeIncluded = true;

    controller.setSalesBasis(basis);

    QCOMPARE(stateSpy.count(), 1);
    QCOMPARE(controller.salesBasis().m_isRefundDeducted, false);
    QCOMPARE(controller.salesBasis().m_isShippingFeeIncluded, true);
    QCOMPARE(source.requests().size(), 4);
    QTRY_COMPARE(settings.salesBasisSaveCount(), 1);
    QCOMPARE(settings.salesBasis().m_isRefundDeducted, false);
    QCOMPARE(settings.salesBasis().m_isShippingFeeIncluded, true);

    basis.m_isRefundDeducted = true;
    controller.setSalesBasis(basis);
    basis.m_isShippingFeeIncluded = false;
    controller.setSalesBasis(basis);

    QCOMPARE(stateSpy.count(), 3);
    QVERIFY(m_mallRequestPool.waitForDone(5000));
    QCOMPARE(settings.salesBasisSaveCount(), 3);
    QCOMPARE(settings.salesBasis().m_isRefundDeducted, true);
    QCOMPARE(settings.salesBasis().m_isShippingFeeIncluded, false);
}

void SageDashboardControllerTest::sameSalesBasisIsIgnored()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    QSignalSpy stateSpy(&controller, &SageDashboardController::stateChanged);

    controller.setSalesBasis(SageSalesBasis{});

    QCOMPARE(stateSpy.count(), 0);
    QVERIFY(m_mallRequestPool.waitForDone(5000));
    QCOMPARE(settings.salesBasisSaveCount(), 0);
}

void SageDashboardControllerTest::salesBasisStaysWhenMetricChanges()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallRequestPool);
    SageSalesBasis basis;
    basis.m_isRefundDeducted = false;
    basis.m_isShippingFeeIncluded = true;
    controller.setSalesBasis(basis);

    controller.setMetric(SageSalesMetric::Visitors);
    controller.setMetric(SageSalesMetric::AverageOrderValue);

    QCOMPARE(controller.salesBasis().m_isRefundDeducted, false);
    QCOMPARE(controller.salesBasis().m_isShippingFeeIncluded, true);
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardControllerTest::salesBasisSavesRunOnMallRequestPool()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    QSemaphore blockerRelease;
    QThreadPool requestPool;
    requestPool.setMaxThreadCount(1);
    requestPool.start([&blockerRelease]() { blockerRelease.acquire(); });
    SageDashboardController controller(source, settings, requestPool);
    SageSalesBasis basis;
    basis.m_isRefundDeducted = false;

    controller.setSalesBasis(basis);
    basis.m_isShippingFeeIncluded = true;
    controller.setSalesBasis(basis);

    const bool isGlobalPoolDone = QThreadPool::globalInstance()->waitForDone(5000);
    const int saveCountWhileBlocked = settings.salesBasisSaveCount();
    blockerRelease.release();
    QVERIFY(requestPool.waitForDone(5000));
    QVERIFY(isGlobalPoolDone);
    QCOMPARE(saveCountWhileBlocked, 0);
    QCOMPARE(settings.salesBasisSaveCount(), 2);
    QCOMPARE(settings.salesBasis().m_isRefundDeducted, false);
    QCOMPARE(settings.salesBasis().m_isShippingFeeIncluded, true);
}

QTEST_MAIN(SageDashboardControllerTest)

#include "SageDashboardControllerTest.moc"
