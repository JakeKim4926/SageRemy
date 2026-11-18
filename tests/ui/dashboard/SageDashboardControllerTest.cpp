#include "ui/dashboard/SageDashboardController.h"

#include "SageTestDashboardSources.h"
#include "SageTestTimeZone.h"
#include "core/dashboard/SageCafe24OrderPlaceSettingDto.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesRequest.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QList>
#include <QObject>
#include <QRegularExpression>
#include <QSemaphore>
#include <QSignalSpy>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QThreadPool>
#include <QTime>
#include <QTimeZone>
#include <QtTypes>

#include <algorithm>
#include <optional>

namespace {

const QDateTime SAGE_TEST_NOW(QDate(2026, 10, 7), QTime(14, 32), kstTimeZone());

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

QStringList cafe24Events(const SageTestEventLog& eventLog)
{
    QStringList events;
    const QStringList allEvents = eventLog.events();
    for (const QString& event : allEvents) {
        if (event.endsWith(QStringLiteral("cafe24")) || event == QStringLiteral("save order places")) {
            events.append(event);
        }
    }
    return events;
}

int cafe24RequestCount(const SageTestMallSalesSource& source)
{
    int count = 0;
    const QList<SageSalesRequest> requests = source.requests();
    for (const SageSalesRequest& request : requests) {
        if (request.m_mall == SageMall::Cafe24) {
            ++count;
        }
    }
    return count;
}

SageCafe24OrderPlaces smartstoreIncludedPlaces()
{
    SageCafe24OrderPlaces places;
    places.m_isSmartstoreIncluded = true;
    return places;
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
    void failureCauseAndServerResponseStaySeparate();
    void failureServerResponseStateAndSizeReachStatus();
    void multiLineFailureCauseIsJoinedButOtherErrorPartsKeepOriginalText();
    void statusTextListsErrorMallsWithoutCausesWhenTwoOrMoreFail();
    void rocketGrowthFailureKeepsErrorKindInStatusAndStatusText();
    void nextRequestClearsRocketGrowthErrorKind();
    void failedMallRecordsErrorTimeAndErrorStatusesListOnlyFailedMalls();
    void nextRequestClearsErrorTime();
    void errorReportTimeIsLastSyncOrControllerNowBeforeFirstSync();
    void syncAndErrorTimesAreKstInAnyProcessTimeZone_data();
    void syncAndErrorTimesAreKstInAnyProcessTimeZone();
    void refundDeductionComesFromSalesSourceAtRequest();
    void refundUndeductibleMallSignalFiresOnlyWhenValueChanges();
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
    void orderPlaceSettingIsOnlyForCafe24();
    void sameOrderPlacesIsIgnored();
    void orderPlacesChangeDeletesAfterCanceledFetchEndsThenSavesThenFetches();
    void orderPlacesChangeKeepsSettingsWhenDeleteFails();
    void orderPlacesDeleteFailureUpdatesLastSyncLikeFetchFailure();
    void orderPlacesChangeShowsErrorWhenSaveFails();
    void periodChangeDuringOrderPlacesChangeFetchesCafe24AfterSave();
    void orderPlacesChangedBackDuringChangeSavesLatestPlaces();
    void orderPlacesChangeOfUnlinkedCafe24OnlySaves();
    void orderPlacesChangeShowsRefreshCaptionWhileCafe24Waits();
    void orderPlacesChangeDuringFirstLoadKeepsFirstLoadCaption();
    void orderPlacesChangeFailureKeepsStateWithoutCafe24Fetch_data();
    void orderPlacesChangeFailureKeepsStateWithoutCafe24Fetch();
    void orderPlacesSaveFailureLogsCauseWithDetailWhenCafe24IsUnlinked();
    void orderPlacesChangeWaitsForCafe24FetchCanceledByPeriodChange();
    void cancelRequestsDuringOrderPlacesChangeFinishesDeleteAndSaveWithoutNewFetch();
    void refreshDuringOrderPlacesChangeIsIgnoredAndCafe24FetchesAfterChange();

private:
    static void waitUntilIdle(const SageDashboardController& controller);

private:
    SageTestMallSalesStore m_mallSalesStore{};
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    settings.setLastSuccess(SageMall::Cafe24, QDateTime(QDate(2026, 10, 6), QTime(23, 10), kstTimeZone()));
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());
    waitUntilIdle(controller);

    const SageMallSalesStatusDto cafe24 = controller.statuses().at(2);
    QCOMPARE(cafe24.m_state, SageMallSalesState::Error);
    QCOMPARE(cafe24.m_errorCause, QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(cafe24.m_lastSuccess,
             std::optional<QDateTime>(QDateTime(QDate(2026, 10, 6), QTime(23, 10), kstTimeZone())));
    QCOMPARE(mallsOf(controller.salesList()), QList<SageMall>({SageMall::Naver, SageMall::Kurly}));
    QCOMPARE(controller.statusText(), QStringLiteral("동기화 완료 2 / 3곳 · 2026.10.07 14:32 · CAFE24 연동 오류 — "
                                                     "인증 만료 (HTTP 401) · 쿠팡 윙 미연동 — sageremy.ini에 "
                                                     "연동 정보 필요"));
}

void SageDashboardControllerTest::failureCauseAndServerResponseStaySeparate()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Coupang});
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    source.setFailureCause(SageMall::Cafe24, QStringLiteral("인증 만료 (HTTP 401)"));
    source.setFailureDetail(SageMall::Cafe24, QStringLiteral("Key=count Value=many (string)"));
    source.setFailureRequest(SageMall::Cafe24, QStringLiteral("orders/count start_date=2026-10-01"));
    source.setFailureServerResponse(SageMall::Cafe24, QStringLiteral("{\"code\": 401, \"message\": \"a · b\"}"));
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());
    waitUntilIdle(controller);

    const SageMallSalesStatusDto cafe24 = controller.statuses().at(2);
    QCOMPARE(cafe24.m_errorCause, QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(cafe24.m_errorDetail, QStringLiteral("Key=count Value=many (string)"));
    QCOMPARE(cafe24.m_errorRequest, QStringLiteral("orders/count start_date=2026-10-01"));
    QCOMPARE(cafe24.m_errorServerResponse, QStringLiteral("{\"code\": 401, \"message\": \"a · b\"}"));
    QCOMPARE(cafe24.m_errorServerResponseState, SageMallServerResponseState::Raw);
    QCOMPARE(controller.statusText(), QStringLiteral("동기화 완료 2 / 3곳 · 2026.10.07 14:32 · CAFE24 연동 오류 — "
                                                     "인증 만료 (HTTP 401) · 쿠팡 윙 미연동 — sageremy.ini에 "
                                                     "연동 정보 필요"));
}

void SageDashboardControllerTest::failureServerResponseStateAndSizeReachStatus()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Naver, SageTestFetchBehavior::Fail);
    source.setFailureServerResponseState(SageMall::Naver, SageMallServerResponseState::TooLong, 421888);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    source.setFailureServerResponseState(SageMall::Cafe24, SageMallServerResponseState::NotApplicable, std::nullopt);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());
    waitUntilIdle(controller);

    const SageMallSalesStatusDto naver = controller.statuses().at(0);
    QCOMPARE(naver.m_errorServerResponseState, SageMallServerResponseState::TooLong);
    QCOMPARE(naver.m_errorServerResponseBytes, std::optional<qint64>(421888));
    const SageMallSalesStatusDto cafe24 = controller.statuses().at(2);
    QCOMPARE(cafe24.m_errorServerResponseState, SageMallServerResponseState::NotApplicable);
    QVERIFY(!cafe24.m_errorServerResponseBytes.has_value());
}

void SageDashboardControllerTest::multiLineFailureCauseIsJoinedButOtherErrorPartsKeepOriginalText()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Coupang});
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    source.setFailureCause(SageMall::Cafe24, QStringLiteral("연동 정보를 저장하지 못했습니다.\n\n사유: 읽기 전용"));
    source.setFailureDetail(SageMall::Cafe24, QStringLiteral("File=/settings/sageremy.ini\n  Error=read only"));
    source.setFailureRequest(SageMall::Cafe24, QStringLiteral("orders start_date=2026-10-01\n  offset=1000"));
    source.setFailureServerResponse(SageMall::Cafe24, QStringLiteral("oops\n  line 2"));
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());
    waitUntilIdle(controller);

    QCOMPARE(controller.statuses().at(2).m_errorCause,
             QStringLiteral("연동 정보를 저장하지 못했습니다. · 사유: 읽기 전용"));
    QCOMPARE(controller.statuses().at(2).m_errorDetail,
             QStringLiteral("File=/settings/sageremy.ini\n  Error=read only"));
    QCOMPARE(controller.statuses().at(2).m_errorRequest, QStringLiteral("orders start_date=2026-10-01\n  offset=1000"));
    QCOMPARE(controller.statuses().at(2).m_errorServerResponse, QStringLiteral("oops\n  line 2"));
    QCOMPARE(controller.statusText(), QStringLiteral("동기화 완료 2 / 3곳 · 2026.10.07 14:32 · CAFE24 연동 오류 — "
                                                     "연동 정보를 저장하지 못했습니다. · 사유: 읽기 전용 · 쿠팡 윙 "
                                                     "미연동 — sageremy.ini에 연동 정보 필요"));
    QVERIFY(!controller.statusText().contains(QChar(u'\n')));
}

void SageDashboardControllerTest::statusTextListsErrorMallsWithoutCausesWhenTwoOrMoreFail()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Kurly});
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Naver, SageTestFetchBehavior::Fail);
    source.setBehavior(SageMall::Coupang, SageTestFetchBehavior::Fail);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    source.setErrorKind(SageMall::Coupang, SageMallErrorKind::RocketGrowth);
    source.setFailureServerResponse(SageMall::Cafe24, QStringLiteral("{\"code\": 401}"));
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());
    waitUntilIdle(controller);

    QCOMPARE(controller.statusText(),
             QStringLiteral("동기화 완료 0 / 3곳 · 2026.10.07 14:32 · 3곳 오류 (스마트스토어 연동 오류 · 쿠팡 윙 "
                            "로켓그로스 오류 · CAFE24 연동 오류) · 마켓컬리 미연동 — sageremy.ini에 연동 정보 필요"));
}

void SageDashboardControllerTest::rocketGrowthFailureKeepsErrorKindInStatusAndStatusText()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Coupang, SageTestFetchBehavior::Fail);
    source.setErrorKind(SageMall::Coupang, SageMallErrorKind::RocketGrowth);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());
    waitUntilIdle(controller);

    const QList<SageMallSalesStatusDto> statuses = controller.statuses();
    QCOMPARE(statuses.at(1).m_state, SageMallSalesState::Error);
    QCOMPARE(statuses.at(1).m_errorKind, SageMallErrorKind::RocketGrowth);
    QCOMPARE(statuses.at(1).m_errorCause, QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(statuses.at(2).m_errorKind, SageMallErrorKind::Connection);
    QCOMPARE(mallsOf(controller.salesList()), QList<SageMall>({SageMall::Naver, SageMall::Kurly}));
    QCOMPARE(controller.statusText(),
             QStringLiteral("동기화 완료 2 / 4곳 · 2026.10.07 14:32 · 2곳 오류 (쿠팡 윙 로켓그로스 오류 · CAFE24 "
                            "연동 오류)"));
}

void SageDashboardControllerTest::nextRequestClearsRocketGrowthErrorKind()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Coupang, SageTestFetchBehavior::Fail);
    source.setErrorKind(SageMall::Coupang, SageMallErrorKind::RocketGrowth);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    QCOMPARE(controller.statuses().at(1).m_errorKind, SageMallErrorKind::RocketGrowth);

    source.setErrorKind(SageMall::Coupang, SageMallErrorKind::Connection);
    controller.refresh(monthRange());
    waitUntilIdle(controller);

    QCOMPARE(controller.statuses().at(1).m_state, SageMallSalesState::Error);
    QCOMPARE(controller.statuses().at(1).m_errorKind, SageMallErrorKind::Connection);
}

void SageDashboardControllerTest::failedMallRecordsErrorTimeAndErrorStatusesListOnlyFailedMalls()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Naver});
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    source.setBehavior(SageMall::Coupang, SageTestFetchBehavior::Fail);
    source.setErrorKind(SageMall::Coupang, SageMallErrorKind::RocketGrowth);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());
    waitUntilIdle(controller);

    const QList<SageMallSalesStatusDto> errorStatuses = controller.errorStatuses();
    QCOMPARE(errorStatuses.size(), 2);
    QCOMPARE(errorStatuses.at(0).m_mall, SageMall::Coupang);
    QCOMPARE(errorStatuses.at(0).m_errorKind, SageMallErrorKind::RocketGrowth);
    QCOMPARE(errorStatuses.at(1).m_mall, SageMall::Cafe24);
    QCOMPARE(errorStatuses.at(0).m_errorTime, std::optional<QDateTime>(SAGE_TEST_NOW));
    QCOMPARE(errorStatuses.at(1).m_errorTime, std::optional<QDateTime>(SAGE_TEST_NOW));
    QVERIFY(!controller.statuses().at(3).m_errorTime.has_value());
    QCOMPARE(controller.errorReportTime(), SAGE_TEST_NOW);
}

void SageDashboardControllerTest::errorReportTimeIsLastSyncOrControllerNowBeforeFirstSync()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setAllBehaviors(SageTestFetchBehavior::WaitForCancel);
    source.setBehavior(SageMall::Naver, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);

    controller.start(monthRange());
    QTRY_COMPARE(controller.errorStatuses().size(), 1);
    QVERIFY(controller.isBusy());
    QCOMPARE(controller.errorReportTime(), SAGE_TEST_NOW);
    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));

    source.setAllBehaviors(SageTestFetchBehavior::Fail);
    controller.start(monthRange());
    waitUntilIdle(controller);
    const QDateTime laterNow(QDate(2026, 10, 7), QTime(15, 0), kstTimeZone());
    controller.setFixedNow(laterNow);

    QCOMPARE(controller.errorReportTime(), SAGE_TEST_NOW);
}

void SageDashboardControllerTest::syncAndErrorTimesAreKstInAnyProcessTimeZone_data()
{
    SageTestTimeZone::addNonKstTimeZoneRows();
}

void SageDashboardControllerTest::syncAndErrorTimesAreKstInAnyProcessTimeZone()
{
    QFETCH(QByteArray, timeZone);
    QFETCH(int, januaryOffsetSeconds);
    const SageTestTimeZone::SageTestTimeZoneScope timeZoneScope(timeZone);
    QCOMPARE(SageTestTimeZone::localJanuaryOffsetSeconds(), januaryOffsetSeconds);
    const QDateTime utcEvening(QDate(2026, 10, 7), QTime(20, 0), QTimeZone::UTC);
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Coupang});
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(utcEvening);

    controller.start(monthRange());
    waitUntilIdle(controller);

    QCOMPARE(controller.syncText(), QStringLiteral("마지막 동기화 2026.10.08 05:00"));
    QVERIFY(controller.statusText().startsWith(QStringLiteral("동기화 완료 2 / 3곳 · 2026.10.08 05:00")));
    const QList<SageMallSalesStatusDto> errorStatuses = controller.errorStatuses();
    QCOMPARE(errorStatuses.size(), 1);
    QVERIFY(errorStatuses.at(0).m_errorTime.has_value());
    QCOMPARE(errorStatuses.at(0).m_errorTime.value(), utcEvening);
    QCOMPARE(errorStatuses.at(0).m_errorTime->offsetFromUtc(), 32400);
    QCOMPARE(controller.errorReportTime().offsetFromUtc(), 32400);
}

void SageDashboardControllerTest::nextRequestClearsErrorTime()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    QVERIFY(controller.statuses().at(2).m_errorTime.has_value());

    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Succeed);
    controller.refresh(monthRange());
    waitUntilIdle(controller);

    QCOMPARE(controller.statuses().at(2).m_state, SageMallSalesState::Normal);
    QVERIFY(!controller.statuses().at(2).m_errorTime.has_value());
    QVERIFY(controller.errorStatuses().isEmpty());
}

void SageDashboardControllerTest::refundDeductionComesFromSalesSourceAtRequest()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    QVERIFY(!controller.hasRefundUndeductibleMall());

    source.setRefundUndeductibleMalls({SageMall::Coupang});
    controller.start(monthRange());
    waitUntilIdle(controller);

    const QList<SageMallSalesStatusDto> statuses = controller.statuses();
    QVERIFY(statuses.at(0).m_canDeductAllRefunds);
    QVERIFY(!statuses.at(1).m_canDeductAllRefunds);
    QVERIFY(controller.hasRefundUndeductibleMall());

    source.setRefundUndeductibleMalls({});
    controller.changePeriod(weekRange());
    waitUntilIdle(controller);

    QVERIFY(controller.statuses().at(1).m_canDeductAllRefunds);
    QVERIFY(!controller.hasRefundUndeductibleMall());
}

void SageDashboardControllerTest::refundUndeductibleMallSignalFiresOnlyWhenValueChanges()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    QSignalSpy noteSpy(&controller, &SageDashboardController::refundUndeductibleMallChanged);

    source.setRefundUndeductibleMalls({SageMall::Coupang});
    controller.start(monthRange());
    waitUntilIdle(controller);
    QCOMPARE(noteSpy.count(), 1);
    QCOMPARE(noteSpy.at(0).at(0).toBool(), true);

    controller.refresh(monthRange());
    waitUntilIdle(controller);
    QCOMPARE(noteSpy.count(), 1);

    source.setRefundUndeductibleMalls({});
    controller.changePeriod(weekRange());
    waitUntilIdle(controller);
    QCOMPARE(noteSpy.count(), 2);
    QCOMPARE(noteSpy.at(1).at(0).toBool(), false);

    controller.refresh(weekRange());
    waitUntilIdle(controller);
    QCOMPARE(noteSpy.count(), 2);
}

void SageDashboardControllerTest::successSavesLastSuccessTime()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Kurly, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);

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

    const SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);

    QCOMPARE(controller.salesBasis().m_isRefundDeducted, false);
    QCOMPARE(controller.salesBasis().m_isShippingFeeIncluded, true);
    QCOMPARE(settings.salesBasisSaveCount(), 0);
}

void SageDashboardControllerTest::salesBasisChangeSavesAndRecalculatesWithoutRequest()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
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
    SageDashboardController controller(source, settings, m_mallSalesStore, requestPool);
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

void SageDashboardControllerTest::orderPlaceSettingIsOnlyForCafe24()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Coupang});
    settings.setLastSuccess(SageMall::Cafe24, QDateTime(QDate(2026, 10, 6), QTime(23, 10), kstTimeZone()));
    SageCafe24OrderPlaces places;
    places.m_isCoupangIncluded = true;
    places.m_isOtherMarketIncluded = false;
    settings.setCafe24OrderPlaces(places);
    SageTestMallSalesSource source;
    const SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);

    QVERIFY(!controller.orderPlaceSetting(SageMall::Naver).has_value());
    QVERIFY(!controller.orderPlaceSetting(SageMall::Coupang).has_value());
    QVERIFY(!controller.orderPlaceSetting(SageMall::Kurly).has_value());
    const std::optional<SageCafe24OrderPlaceSettingDto> setting = controller.orderPlaceSetting(SageMall::Cafe24);
    QVERIFY(setting.has_value());
    QVERIFY(setting->m_places == places);
    QCOMPARE(setting->m_isNaverLinked, true);
    QCOMPARE(setting->m_isCoupangLinked, false);
    QCOMPARE(setting->m_hasFetchedSales, true);

    settings.setUnlinkedMalls({SageMall::Naver, SageMall::Cafe24});
    const std::optional<SageCafe24OrderPlaceSettingDto> unlinkedSetting =
        controller.orderPlaceSetting(SageMall::Cafe24);
    QVERIFY(unlinkedSetting.has_value());
    QCOMPARE(unlinkedSetting->m_isNaverLinked, false);
    QCOMPARE(unlinkedSetting->m_isCoupangLinked, true);
    QCOMPARE(unlinkedSetting->m_hasFetchedSales, false);

    SageTestMallSettingsRepository neverFetchedSettings;
    const SageDashboardController neverFetchedController(source, neverFetchedSettings, m_mallSalesStore,
                                                         m_mallRequestPool);
    QCOMPARE(neverFetchedController.orderPlaceSetting(SageMall::Cafe24)->m_hasFetchedSales, false);
}

void SageDashboardControllerTest::sameOrderPlacesIsIgnored()
{
    SageTestMallSettingsRepository settings;
    settings.setCafe24OrderPlaces(smartstoreIncludedPlaces());
    SageTestMallSalesSource source;
    SageTestMallSalesStore store;
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    QSignalSpy stateSpy(&controller, &SageDashboardController::stateChanged);

    controller.changeOrderPlaces(smartstoreIncludedPlaces());

    QCOMPARE(stateSpy.count(), 0);
    QVERIFY(!controller.isBusy());
    QVERIFY(m_mallRequestPool.waitForDone(5000));
    QVERIFY(store.deletedMalls().isEmpty());
    QCOMPARE(settings.cafe24OrderPlacesSaveCount(), 0);
    QCOMPARE(source.requests().size(), 4);
}

void SageDashboardControllerTest::orderPlacesChangeDeletesAfterCanceledFetchEndsThenSavesThenFetches()
{
    SageTestEventLog eventLog;
    SageTestMallSettingsRepository settings;
    settings.setEventLog(&eventLog);
    SageTestMallSalesSource source;
    source.setEventLog(&eventLog);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::FinishLateAfterCancel);
    SageTestMallSalesStore store;
    store.setEventLog(&eventLog);
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    QTRY_VERIFY(eventLog.events().contains(QStringLiteral("fetch start cafe24")));
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Succeed);

    controller.changeOrderPlaces(smartstoreIncludedPlaces());

    QVERIFY(controller.isBusy());
    QCOMPARE(controller.statuses().at(2).m_state, SageMallSalesState::Loading);
    QVERIFY(controller.orderPlaceSetting(SageMall::Cafe24)->m_places == smartstoreIncludedPlaces());
    QTRY_COMPARE_WITH_TIMEOUT(statesOf(controller),
                              QList<SageMallSalesState>({SageMallSalesState::Normal, SageMallSalesState::Normal,
                                                         SageMallSalesState::Loading, SageMallSalesState::Normal}),
                              5000);
    QVERIFY(!mallsOf(controller.salesList()).contains(SageMall::Cafe24));
    waitUntilIdle(controller);
    QCOMPARE(cafe24Events(eventLog),
             QStringList({QStringLiteral("fetch start cafe24"), QStringLiteral("fetch end cafe24"),
                          QStringLiteral("delete cafe24"), QStringLiteral("save order places"),
                          QStringLiteral("fetch start cafe24"), QStringLiteral("fetch end cafe24")}));
    QVERIFY(settings.cafe24OrderPlaces() == smartstoreIncludedPlaces());
    QCOMPARE(store.deletedMalls(), QList<SageMall>({SageMall::Cafe24}));
    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Normal));
    QVERIFY(mallsOf(controller.salesList()).contains(SageMall::Cafe24));
    QCOMPARE(cafe24RequestCount(source), 2);
}

void SageDashboardControllerTest::orderPlacesChangeKeepsSettingsWhenDeleteFails()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageTestMallSalesStore store;
    store.setFailing(true);
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);

    controller.changeOrderPlaces(smartstoreIncludedPlaces());
    waitUntilIdle(controller);

    QCOMPARE(store.deletedMalls(), QList<SageMall>({SageMall::Cafe24}));
    QCOMPARE(settings.cafe24OrderPlacesSaveCount(), 0);
    QVERIFY(settings.cafe24OrderPlaces() == SageCafe24OrderPlaces{});
    QVERIFY(controller.orderPlaceSetting(SageMall::Cafe24)->m_places == SageCafe24OrderPlaces{});
    const SageMallSalesStatusDto cafe24 = controller.statuses().at(2);
    QCOMPARE(cafe24.m_state, SageMallSalesState::Error);
    QCOMPARE(cafe24.m_errorCause, QStringLiteral("매출 기록 파일을 열 수 없습니다."));
    QCOMPARE(cafe24.m_errorDetail, QStringLiteral("DBPath=/data/sageremy.db, Error=disk I/O error"));
    QVERIFY(!mallsOf(controller.salesList()).contains(SageMall::Cafe24));
    QCOMPARE(cafe24RequestCount(source), 1);
}

void SageDashboardControllerTest::orderPlacesDeleteFailureUpdatesLastSyncLikeFetchFailure()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageTestMallSalesStore store;
    store.setFailing(true);
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    controller.setFixedNow(SAGE_TEST_NOW.addSecs(3600));

    controller.changeOrderPlaces(smartstoreIncludedPlaces());
    waitUntilIdle(controller);

    QCOMPARE(controller.statuses().at(2).m_state, SageMallSalesState::Error);
    QCOMPARE(controller.syncText(), QStringLiteral("마지막 동기화 2026.10.07 15:32"));
    QCOMPARE(controller.statusText(), QStringLiteral("동기화 완료 3 / 4곳 · 2026.10.07 15:32 · CAFE24 연동 오류 — "
                                                     "매출 기록 파일을 열 수 없습니다."));
}

void SageDashboardControllerTest::orderPlacesChangeShowsErrorWhenSaveFails()
{
    SageTestMallSettingsRepository settings;
    settings.setCafe24OrderPlacesSaveFailing(true);
    SageTestMallSalesSource source;
    SageTestMallSalesStore store;
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);

    controller.changeOrderPlaces(smartstoreIncludedPlaces());
    waitUntilIdle(controller);

    QCOMPARE(store.deletedMalls(), QList<SageMall>({SageMall::Cafe24}));
    QCOMPARE(settings.cafe24OrderPlacesSaveCount(), 1);
    QVERIFY(settings.cafe24OrderPlaces() == SageCafe24OrderPlaces{});
    const SageMallSalesStatusDto cafe24 = controller.statuses().at(2);
    QCOMPARE(cafe24.m_state, SageMallSalesState::Error);
    QCOMPARE(cafe24.m_errorCause, QStringLiteral("설정 파일 저장 실패."));
    QCOMPARE(cafe24.m_errorDetail, QStringLiteral("File=/settings/sageremy.ini"));
    QCOMPARE(cafe24RequestCount(source), 1);
}

void SageDashboardControllerTest::periodChangeDuringOrderPlacesChangeFetchesCafe24AfterSave()
{
    SageTestEventLog eventLog;
    SageTestMallSettingsRepository settings;
    settings.setEventLog(&eventLog);
    SageTestMallSalesSource source;
    source.setEventLog(&eventLog);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::FinishLateAfterCancel);
    SageTestMallSalesStore store;
    store.setEventLog(&eventLog);
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    QTRY_VERIFY(eventLog.events().contains(QStringLiteral("fetch start cafe24")));
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Succeed);

    controller.changeOrderPlaces(smartstoreIncludedPlaces());
    controller.changePeriod(weekRange());
    waitUntilIdle(controller);

    QCOMPARE(cafe24Events(eventLog),
             QStringList({QStringLiteral("fetch start cafe24"), QStringLiteral("fetch end cafe24"),
                          QStringLiteral("delete cafe24"), QStringLiteral("save order places"),
                          QStringLiteral("fetch start cafe24"), QStringLiteral("fetch end cafe24")}));
    QCOMPARE(cafe24RequestCount(source), 2);
    QCOMPARE(source.requests().constLast().m_mall, SageMall::Cafe24);
    QCOMPARE(source.requests().constLast().m_range.firstDate(), weekRange().firstDate());
    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Normal));
}

void SageDashboardControllerTest::orderPlacesChangedBackDuringChangeSavesLatestPlaces()
{
    SageTestEventLog eventLog;
    SageTestMallSettingsRepository settings;
    settings.setEventLog(&eventLog);
    SageTestMallSalesSource source;
    source.setEventLog(&eventLog);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::FinishLateAfterCancel);
    SageTestMallSalesStore store;
    store.setEventLog(&eventLog);
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    QTRY_VERIFY(eventLog.events().contains(QStringLiteral("fetch start cafe24")));
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Succeed);

    controller.changeOrderPlaces(smartstoreIncludedPlaces());
    controller.changeOrderPlaces(SageCafe24OrderPlaces{});
    waitUntilIdle(controller);

    QCOMPARE(cafe24Events(eventLog),
             QStringList({QStringLiteral("fetch start cafe24"), QStringLiteral("fetch end cafe24"),
                          QStringLiteral("delete cafe24"), QStringLiteral("save order places"),
                          QStringLiteral("delete cafe24"), QStringLiteral("save order places"),
                          QStringLiteral("fetch start cafe24"), QStringLiteral("fetch end cafe24")}));
    QVERIFY(settings.cafe24OrderPlaces() == SageCafe24OrderPlaces{});
    QVERIFY(controller.orderPlaceSetting(SageMall::Cafe24)->m_places == SageCafe24OrderPlaces{});
    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Normal));
}

void SageDashboardControllerTest::orderPlacesChangeOfUnlinkedCafe24OnlySaves()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Cafe24});
    SageTestMallSalesSource source;
    SageTestMallSalesStore store;
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    controller.setFixedNow(SAGE_TEST_NOW.addSecs(3600));
    QSignalSpy stateSpy(&controller, &SageDashboardController::stateChanged);

    controller.changeOrderPlaces(smartstoreIncludedPlaces());

    QVERIFY(!controller.isBusy());
    QTRY_COMPARE(stateSpy.count(), 2);
    QVERIFY(settings.cafe24OrderPlaces() == smartstoreIncludedPlaces());
    QCOMPARE(store.deletedMalls(), QList<SageMall>({SageMall::Cafe24}));
    QCOMPARE(controller.statuses().at(2).m_state, SageMallSalesState::Unlinked);
    QCOMPARE(cafe24RequestCount(source), 0);
    QCOMPARE(controller.syncText(), QStringLiteral("마지막 동기화 2026.10.07 14:32"));
}

void SageDashboardControllerTest::orderPlacesChangeShowsRefreshCaptionWhileCafe24Waits()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    SageTestMallSalesStore store;
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);

    controller.changeOrderPlaces(smartstoreIncludedPlaces());

    QVERIFY(controller.isBusy());
    QCOMPARE(controller.syncText(), QStringLiteral("동기화 중…"));
    QCOMPARE(controller.statusText(), QStringLiteral("동기화 중 — 3 / 4곳 완료"));
    waitUntilIdle(controller);
    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Normal));
}

void SageDashboardControllerTest::orderPlacesChangeDuringFirstLoadKeepsFirstLoadCaption()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setAllBehaviors(SageTestFetchBehavior::WaitForCancel);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Succeed);
    SageTestMallSalesStore store;
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    QTRY_COMPARE(controller.statuses().at(2).m_state, SageMallSalesState::Normal);

    controller.changeOrderPlaces(smartstoreIncludedPlaces());

    QVERIFY(controller.isBusy());
    QCOMPARE(controller.syncText(), QStringLiteral("처음 데이터를 받는 중…"));
    QCOMPARE(controller.statusText(), QStringLiteral("처음 데이터를 받는 중 — 0 / 4곳 완료"));
    QTRY_COMPARE_WITH_TIMEOUT(controller.statuses().at(2).m_state, SageMallSalesState::Normal, 5000);
    QCOMPARE(controller.syncText(), QStringLiteral("처음 데이터를 받는 중…"));

    controller.cancelRequests();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageDashboardControllerTest::orderPlacesChangeFailureKeepsStateWithoutCafe24Fetch_data()
{
    QTest::addColumn<bool>("isCafe24Linked");

    QTest::newRow("unlinked") << false;
    QTest::newRow("empty range") << true;
}

void SageDashboardControllerTest::orderPlacesChangeFailureKeepsStateWithoutCafe24Fetch()
{
    QFETCH(bool, isCafe24Linked);
    SageTestMallSettingsRepository settings;
    if (!isCafe24Linked) {
        settings.setUnlinkedMalls({SageMall::Cafe24});
    }
    SageTestMallSalesSource source;
    SageTestMallSalesStore store;
    store.setFailing(true);
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    if (isCafe24Linked) {
        controller.changePeriod(SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(14, 0), QTime(14, 0)));
    }
    controller.setFixedNow(SAGE_TEST_NOW.addSecs(3600));
    QSignalSpy stateSpy(&controller, &SageDashboardController::stateChanged);
    QTest::ignoreMessage(QtWarningMsg,
                         QRegularExpression(QStringLiteral("^매출 기록 파일을 열 수 없습니다[.] "
                                                           "DBPath=/data/sageremy[.]db, Error=disk I/O error$")));

    controller.changeOrderPlaces(smartstoreIncludedPlaces());

    QVERIFY(!controller.isBusy());
    QTRY_COMPARE(stateSpy.count(), 2);
    QCOMPARE(store.deletedMalls(), QList<SageMall>({SageMall::Cafe24}));
    QCOMPARE(settings.cafe24OrderPlacesSaveCount(), 0);
    const SageMallSalesStatusDto cafe24 = controller.statuses().at(2);
    QCOMPARE(cafe24.m_state, isCafe24Linked ? SageMallSalesState::EmptyRange : SageMallSalesState::Unlinked);
    QVERIFY(cafe24.m_errorCause.isEmpty());
    QCOMPARE(controller.syncText(), QStringLiteral("마지막 동기화 2026.10.07 14:32"));
    QCOMPARE(cafe24RequestCount(source), isCafe24Linked ? 1 : 0);
}

void SageDashboardControllerTest::orderPlacesSaveFailureLogsCauseWithDetailWhenCafe24IsUnlinked()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Cafe24});
    settings.setCafe24OrderPlacesSaveFailing(true);
    SageTestMallSalesSource source;
    SageTestMallSalesStore store;
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    waitUntilIdle(controller);
    QSignalSpy stateSpy(&controller, &SageDashboardController::stateChanged);
    QTest::ignoreMessage(QtWarningMsg,
                         QRegularExpression(QStringLiteral("^설정 파일 저장 실패[.] File=/settings/sageremy[.]ini$")));

    controller.changeOrderPlaces(smartstoreIncludedPlaces());

    QTRY_COMPARE(stateSpy.count(), 2);
    QCOMPARE(settings.cafe24OrderPlacesSaveCount(), 1);
    QCOMPARE(controller.statuses().at(2).m_state, SageMallSalesState::Unlinked);
}

void SageDashboardControllerTest::orderPlacesChangeWaitsForCafe24FetchCanceledByPeriodChange()
{
    SageTestEventLog eventLog;
    SageTestMallSettingsRepository settings;
    settings.setEventLog(&eventLog);
    SageTestMallSalesSource source;
    source.setEventLog(&eventLog);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::FinishLateAfterCancel);
    SageTestMallSalesStore store;
    store.setEventLog(&eventLog);
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    QTRY_VERIFY(eventLog.events().contains(QStringLiteral("fetch start cafe24")));
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::WaitForCancel);
    controller.changePeriod(weekRange());
    QTRY_COMPARE(cafe24Events(eventLog).count(QStringLiteral("fetch start cafe24")), 2);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Succeed);

    controller.changeOrderPlaces(smartstoreIncludedPlaces());
    waitUntilIdle(controller);

    QCOMPARE(cafe24Events(eventLog),
             QStringList({QStringLiteral("fetch start cafe24"), QStringLiteral("fetch start cafe24"),
                          QStringLiteral("fetch end cafe24"), QStringLiteral("fetch end cafe24"),
                          QStringLiteral("delete cafe24"), QStringLiteral("save order places"),
                          QStringLiteral("fetch start cafe24"), QStringLiteral("fetch end cafe24")}));
    QCOMPARE(source.requests().constLast().m_mall, SageMall::Cafe24);
    QCOMPARE(source.requests().constLast().m_range.firstDate(), weekRange().firstDate());
    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Normal));
}

void SageDashboardControllerTest::cancelRequestsDuringOrderPlacesChangeFinishesDeleteAndSaveWithoutNewFetch()
{
    SageTestEventLog eventLog;
    SageTestMallSettingsRepository settings;
    settings.setEventLog(&eventLog);
    SageTestMallSalesSource source;
    source.setEventLog(&eventLog);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::FinishLateAfterCancel);
    SageTestMallSalesStore store;
    store.setEventLog(&eventLog);
    QThreadPool requestPool;
    requestPool.setMaxThreadCount(8);
    SageDashboardController controller(source, settings, store, requestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    QTRY_VERIFY(eventLog.events().contains(QStringLiteral("fetch start cafe24")));
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Succeed);
    controller.changeOrderPlaces(smartstoreIncludedPlaces());

    controller.cancelRequests();
    QVERIFY(requestPool.waitForDone(5000));

    QCOMPARE(cafe24Events(eventLog),
             QStringList({QStringLiteral("fetch start cafe24"), QStringLiteral("fetch end cafe24"),
                          QStringLiteral("delete cafe24"), QStringLiteral("save order places")}));
    QVERIFY(settings.cafe24OrderPlaces() == smartstoreIncludedPlaces());
    QCOMPARE(store.deletedMalls(), QList<SageMall>({SageMall::Cafe24}));
    QCOMPARE(cafe24RequestCount(source), 1);
}

void SageDashboardControllerTest::refreshDuringOrderPlacesChangeIsIgnoredAndCafe24FetchesAfterChange()
{
    SageTestEventLog eventLog;
    SageTestMallSettingsRepository settings;
    settings.setEventLog(&eventLog);
    SageTestMallSalesSource source;
    source.setEventLog(&eventLog);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::FinishLateAfterCancel);
    SageTestMallSalesStore store;
    store.setEventLog(&eventLog);
    SageDashboardController controller(source, settings, store, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    controller.start(monthRange());
    QTRY_COMPARE(source.requests().size(), 4);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Succeed);
    controller.changeOrderPlaces(smartstoreIncludedPlaces());

    controller.refresh(monthRange());

    QVERIFY(controller.isBusy());
    QCOMPARE(controller.syncText(), QStringLiteral("처음 데이터를 받는 중…"));
    waitUntilIdle(controller);
    QCOMPARE(source.requests().size(), 5);
    QCOMPARE(source.requests().constLast().m_mall, SageMall::Cafe24);
    QCOMPARE(cafe24Events(eventLog),
             QStringList({QStringLiteral("fetch start cafe24"), QStringLiteral("fetch end cafe24"),
                          QStringLiteral("delete cafe24"), QStringLiteral("save order places"),
                          QStringLiteral("fetch start cafe24"), QStringLiteral("fetch end cafe24")}));
    QCOMPARE(statesOf(controller), QList<SageMallSalesState>(4, SageMallSalesState::Normal));
}

QTEST_MAIN(SageDashboardControllerTest)

#include "SageDashboardControllerTest.moc"
