#include "ui/dashboard/SageDashboardController.h"

#include "SageDefine.h"
#include "core/dashboard/ISageMallSalesSource.h"
#include "core/dashboard/ISageMallSettingsRepository.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/SageUiLog.h"

#include <QFileInfo>
#include <QFuture>
#include <QLoggingCategory>
#include <QThreadPool>
#include <QtConcurrentRun>

#include <functional>
#include <utility>

namespace {

QDateTime currentDateTimeOf(const QDateTime& fixedNow)
{
    return fixedNow.isValid() ? fixedNow : QDateTime::currentDateTime();
}

}

SageDashboardController::SageDashboardController(const ISageMallSalesSource& salesSource,
                                                 const ISageMallSettingsRepository& settingsRepository,
                                                 QThreadPool& mallRequestPool, QObject* parent)
    : QObject(parent)
    , m_salesSource(salesSource)
    , m_settingsRepository(settingsRepository)
    , m_mallRequestPool(mallRequestPool)
    , m_salesBasis(settingsRepository.salesBasis())
{
    for (const SageMall mall : SAGE_MALLS) {
        SageMallFetchState state;
        state.m_mall = mall;
        m_mallStates.append(state);
    }
}

void SageDashboardController::setFixedNow(const QDateTime& now)
{
    m_fixedNow = now;
}

SageSalesMetric SageDashboardController::metric() const
{
    return m_metric;
}

SageSalesBasis SageDashboardController::salesBasis() const
{
    return m_salesBasis;
}

QString SageDashboardController::settingsFilePath() const
{
    return m_settingsRepository.filePath();
}

QList<SageMallSalesDto> SageDashboardController::salesList() const
{
    QList<SageMallSalesDto> salesList;
    for (const SageMallFetchState& state : m_mallStates) {
        const bool isDataRequest = state.m_requestState == SageMallRequestState::Pending ||
                                   state.m_requestState == SageMallRequestState::Succeeded;
        if (isDataRequest && state.m_sales.has_value()) {
            salesList.append(*state.m_sales);
        }
    }
    return salesList;
}

QList<SageMallSalesStatusDto> SageDashboardController::statuses() const
{
    QList<SageMallSalesStatusDto> statuses;
    for (const SageMallFetchState& state : m_mallStates) {
        SageMallSalesStatusDto status;
        status.m_mall = state.m_mall;
        status.m_state = displayState(state);
        status.m_errorCause = state.m_errorCause;
        status.m_lastSuccess = state.m_lastSuccess;
        statuses.append(status);
    }
    return statuses;
}

bool SageDashboardController::isBusy() const
{
    return countRequestState(SageMallRequestState::Pending) > SAGE_SALES_MALL_COUNT_NONE;
}

QString SageDashboardController::syncText() const
{
    if (isBusy()) {
        if (m_syncMode == SageSyncMode::FirstLoad) {
            return SAGE_UI_SALES_SYNC_ONGOING_FORMAT.arg(SAGE_UI_SALES_SYNC_FIRST_LOAD);
        }
        if (m_syncMode == SageSyncMode::PeriodChange) {
            return SAGE_UI_SALES_SYNC_PERIOD_CHANGE_CAPTION;
        }
        return SAGE_UI_SALES_SYNC_ONGOING_FORMAT.arg(SAGE_UI_SALES_SYNC_REFRESH);
    }
    if (linkedMallCount() == SAGE_SALES_MALL_COUNT_NONE) {
        return SAGE_UI_SALES_NO_LINKED_MALL;
    }
    if (!m_lastSyncTime.has_value()) {
        return SAGE_UI_SALES_LAST_SYNC_NONE;
    }
    return SAGE_UI_SALES_LAST_SYNC_FORMAT.arg(syncTimeText());
}

QString SageDashboardController::statusText() const
{
    const int linkedCount = linkedMallCount();
    if (linkedCount == SAGE_SALES_MALL_COUNT_NONE) {
        return SAGE_UI_SALES_SYNC_NO_LINKED_MALL_FORMAT.arg(SAGE_UI_SALES_NO_LINKED_MALL, settingsFileName());
    }
    if (m_range.isEmpty()) {
        return SAGE_UI_SALES_SYNC_EMPTY_RANGE_FORMAT.arg(SageSalesFormatter::periodLabel(SageSalesPeriod::Today),
                                                         SageSalesFormatter::hourLabel(m_range.startTime()),
                                                         SageSalesFormatter::hourLabel(m_range.endTime()));
    }
    if (isBusy()) {
        const int doneCount = linkedCount - countRequestState(SageMallRequestState::Pending);
        const QString modeLabel = m_syncMode == SageSyncMode::FirstLoad      ? SAGE_UI_SALES_SYNC_FIRST_LOAD
                                  : m_syncMode == SageSyncMode::PeriodChange ? SAGE_UI_SALES_SYNC_PERIOD_CHANGE
                                                                             : SAGE_UI_SALES_SYNC_REFRESH;
        return SAGE_UI_SALES_SYNC_PROGRESS_FORMAT.arg(modeLabel).arg(doneCount).arg(linkedCount);
    }

    QString text = SAGE_UI_SALES_SYNC_DONE_FORMAT.arg(countRequestState(SageMallRequestState::Succeeded))
                       .arg(linkedCount)
                       .arg(syncTimeText());
    for (const SageMallFetchState& state : m_mallStates) {
        if (state.m_requestState == SageMallRequestState::Failed) {
            text += SAGE_UI_SALES_SYNC_ERROR_FORMAT.arg(SageSalesFormatter::mallShortName(state.m_mall),
                                                        state.m_errorCause);
        }
    }
    for (const SageMallFetchState& state : m_mallStates) {
        if (state.m_requestState == SageMallRequestState::Unlinked) {
            text += SAGE_UI_SALES_SYNC_UNLINKED_FORMAT.arg(SageSalesFormatter::mallShortName(state.m_mall),
                                                           settingsFileName());
        }
    }
    return text;
}

void SageDashboardController::start(const SageSalesPeriodRange& range)
{
    m_range = range;
    requestAll(SageSyncMode::FirstLoad, false);
}

void SageDashboardController::changePeriod(const SageSalesPeriodRange& range)
{
    m_range = range;
    requestAll(SageSyncMode::PeriodChange, false);
}

void SageDashboardController::refresh(const SageSalesPeriodRange& range)
{
    if (isBusy()) {
        return;
    }
    m_range = range;
    requestAll(SageSyncMode::Refresh, true);
}

void SageDashboardController::cancelRequests()
{
    for (QFutureWatcher<SageMallFetchResult>* watcher : std::as_const(m_watchers)) {
        watcher->disconnect(this);
        watcher->cancel();
        watcher->deleteLater();
    }
    m_watchers.clear();
}

void SageDashboardController::setMetric(SageSalesMetric metric)
{
    if (metric == m_metric) {
        return;
    }
    m_metric = metric;
    emitStateChanged();
}

void SageDashboardController::setSalesBasis(const SageSalesBasis& basis)
{
    if (basis == m_salesBasis) {
        return;
    }
    m_salesBasis = basis;
    saveSalesBasis();
    emitStateChanged();
}

void SageDashboardController::fetchMall(QPromise<SageMallFetchResult>& promise, const ISageMallSalesSource& salesSource,
                                        const ISageMallSettingsRepository& settingsRepository,
                                        const SageSalesRequest& request, const QDateTime& fixedNow)
{
    SageMallFetchResult result;
    result.m_mall = request.m_mall;
    QString error;
    result.m_isFetched =
        salesSource.fetchMallSales(request, [&promise]() { return promise.isCanceled(); }, result.m_sales, error);
    if (promise.isCanceled()) {
        return;
    }
    if (result.m_isFetched) {
        const QDateTime successTime = currentDateTimeOf(fixedNow);
        QString saveError;
        if (!settingsRepository.saveLastSuccess(request.m_mall, successTime, saveError)) {
            qCWarning(sageUiLog).noquote() << saveError;
        }
        result.m_lastSuccess = successTime;
    } else {
        result.m_errorCause = error;
        result.m_lastSuccess = settingsRepository.lastSuccess(request.m_mall);
    }
    promise.addResult(result);
}

void SageDashboardController::writeSalesBasis(const ISageMallSettingsRepository& settingsRepository,
                                              const SageSalesBasis& basis)
{
    QString saveError;
    if (!settingsRepository.saveSalesBasis(basis, saveError)) {
        qCWarning(sageUiLog).noquote() << saveError;
    }
}

void SageDashboardController::saveSalesBasis()
{
    const std::function<void()> saveTask = [&settingsRepository = m_settingsRepository, basis = m_salesBasis]() {
        writeSalesBasis(settingsRepository, basis);
    };
    if (m_basisSaveFuture.isFinished()) {
        m_basisSaveFuture = QtConcurrent::run(&m_mallRequestPool, saveTask);
        return;
    }
    m_basisSaveFuture = m_basisSaveFuture.then(&m_mallRequestPool, std::function<void()>(saveTask));
}

void SageDashboardController::requestAll(SageSyncMode mode, bool isKeepingValues)
{
    cancelRequests();
    m_syncMode = mode;
    for (SageMallFetchState& state : m_mallStates) {
        state.m_errorCause.clear();
        if (!isKeepingValues) {
            state.m_sales.reset();
        }
        if (!m_settingsRepository.isLinked(state.m_mall)) {
            state.m_requestState = SageMallRequestState::Unlinked;
            continue;
        }
        if (m_range.isEmpty()) {
            state.m_requestState = SageMallRequestState::Skipped;
            continue;
        }
        requestMall(state);
    }
    finishBatchIfDone();
    emitStateChanged();
}

void SageDashboardController::requestMall(SageMallFetchState& state)
{
    state.m_requestState = SageMallRequestState::Pending;
    SageSalesRequest request;
    request.m_mall = state.m_mall;
    request.m_range = m_range;

    QFutureWatcher<SageMallFetchResult>* watcher = new QFutureWatcher<SageMallFetchResult>(this);
    connect(watcher, &QFutureWatcher<SageMallFetchResult>::finished, this,
            [this, watcher]() { applyFetchResult(*watcher); });
    m_watchers.append(watcher);
    watcher->setFuture(
        QtConcurrent::run(&m_mallRequestPool, [&salesSource = m_salesSource, &settingsRepository = m_settingsRepository,
                                               request, fixedNow = m_fixedNow](QPromise<SageMallFetchResult>& promise) {
            fetchMall(promise, salesSource, settingsRepository, request, fixedNow);
        }));
}

void SageDashboardController::applyFetchResult(QFutureWatcher<SageMallFetchResult>& watcher)
{
    m_watchers.removeOne(&watcher);
    watcher.deleteLater();
    if (!watcher.future().isResultReadyAt(SAGE_FIRST_INDEX)) {
        return;
    }

    const SageMallFetchResult result = watcher.result();
    SageMallFetchState& state = m_mallStates[SAGE_MALLS.indexOf(result.m_mall)];
    state.m_lastSuccess = result.m_lastSuccess;
    if (result.m_isFetched) {
        state.m_requestState = SageMallRequestState::Succeeded;
        state.m_sales = result.m_sales;
        state.m_isVisitorsProvided = result.m_sales.m_isVisitorsProvided;
    } else {
        state.m_requestState = SageMallRequestState::Failed;
        state.m_sales.reset();
        state.m_errorCause = result.m_errorCause;
    }
    finishBatchIfDone();
    emitStateChanged();
}

void SageDashboardController::finishBatchIfDone()
{
    if (!isBusy() && !m_range.isEmpty() && linkedMallCount() > SAGE_SALES_MALL_COUNT_NONE) {
        m_lastSyncTime = currentDateTime();
    }
}

void SageDashboardController::emitStateChanged()
{
    emit stateChanged();
    emit statusTextChanged(statusText());
}

QDateTime SageDashboardController::currentDateTime() const
{
    return currentDateTimeOf(m_fixedNow);
}

SageMallSalesState SageDashboardController::displayState(const SageMallFetchState& state) const
{
    if (state.m_requestState == SageMallRequestState::Unlinked) {
        return SageMallSalesState::Unlinked;
    }
    if (state.m_requestState == SageMallRequestState::Skipped) {
        return SageMallSalesState::EmptyRange;
    }
    if (isNotProvided(state)) {
        return SageMallSalesState::NotProvided;
    }
    if (state.m_requestState == SageMallRequestState::Failed) {
        return SageMallSalesState::Error;
    }
    if (state.m_requestState == SageMallRequestState::Succeeded) {
        return SageMallSalesState::Normal;
    }
    return state.m_sales.has_value() ? SageMallSalesState::Refreshing : SageMallSalesState::Loading;
}

bool SageDashboardController::isNotProvided(const SageMallFetchState& state) const
{
    return SageSalesSummary::isVisitorsMetric(m_metric) && !state.m_isVisitorsProvided;
}

int SageDashboardController::countRequestState(SageMallRequestState requestState) const
{
    int count = SAGE_SALES_MALL_COUNT_NONE;
    for (const SageMallFetchState& state : m_mallStates) {
        if (state.m_requestState == requestState) {
            ++count;
        }
    }
    return count;
}

int SageDashboardController::linkedMallCount() const
{
    return static_cast<int>(m_mallStates.size()) - countRequestState(SageMallRequestState::Unlinked);
}

QString SageDashboardController::syncTimeText() const
{
    if (!m_lastSyncTime.has_value()) {
        return QString();
    }
    return SAGE_UI_SALES_SYNC_TIME_FORMAT.arg(m_lastSyncTime->date().toString(SAGE_UI_PERIOD_DATE_FORMAT),
                                              SageSalesFormatter::hourLabel(m_lastSyncTime->time()));
}

QString SageDashboardController::settingsFileName() const
{
    return QFileInfo(m_settingsRepository.filePath()).fileName();
}
