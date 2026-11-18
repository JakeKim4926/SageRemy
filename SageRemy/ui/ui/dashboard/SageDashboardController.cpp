#include "ui/dashboard/SageDashboardController.h"

#include "SageDefine.h"
#include "core/dashboard/ISageMallSalesSource.h"
#include "core/dashboard/ISageMallSalesStore.h"
#include "core/dashboard/ISageMallSettingsRepository.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/SageUiLog.h"

#include <QFileInfo>
#include <QFuture>
#include <QLoggingCategory>
#include <QString>
#include <QStringList>
#include <QThreadPool>
#include <QtConcurrentRun>

#include <algorithm>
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
                                                 const ISageMallSalesStore& salesStore, QThreadPool& mallRequestPool,
                                                 QObject* parent)
    : QObject(parent)
    , m_salesSource(salesSource)
    , m_settingsRepository(settingsRepository)
    , m_salesStore(salesStore)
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
        status.m_errorKind = state.m_error.m_kind;
        status.m_errorCause = SageSalesFormatter::singleLineCause(state.m_error.m_cause);
        status.m_errorDetail = state.m_error.m_detail;
        status.m_errorRequest = state.m_error.m_request;
        status.m_errorServerResponse = state.m_error.m_serverResponse;
        status.m_errorServerResponseState = state.m_error.m_serverResponseState;
        status.m_errorServerResponseBytes = state.m_error.m_serverResponseBytes;
        status.m_errorTime = state.m_errorTime;
        status.m_lastSuccess = state.m_lastSuccess;
        status.m_canDeductAllRefunds = state.m_canDeductAllRefunds;
        statuses.append(status);
    }
    return statuses;
}

QList<SageMallSalesStatusDto> SageDashboardController::errorStatuses() const
{
    QList<SageMallSalesStatusDto> errorStatuses = statuses();
    errorStatuses.removeIf(
        [](const SageMallSalesStatusDto& status) { return status.m_state != SageMallSalesState::Error; });
    return errorStatuses;
}

bool SageDashboardController::hasRefundUndeductibleMall() const
{
    return std::any_of(m_mallStates.cbegin(), m_mallStates.cend(),
                       [](const SageMallFetchState& state) { return !state.m_canDeductAllRefunds; });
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

QDateTime SageDashboardController::errorReportTime() const
{
    return m_lastSyncTime.value_or(currentDateTime());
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
    text += errorStatusText();
    for (const SageMallFetchState& state : m_mallStates) {
        if (state.m_requestState == SageMallRequestState::Unlinked) {
            text += SAGE_UI_SALES_SYNC_UNLINKED_FORMAT.arg(SageSalesFormatter::mallShortName(state.m_mall),
                                                           settingsFileName());
        }
    }
    return text;
}

QString SageDashboardController::errorStatusText() const
{
    QStringList errorMallLabels;
    QString singleErrorText;
    for (const SageMallFetchState& state : m_mallStates) {
        if (state.m_requestState != SageMallRequestState::Failed) {
            continue;
        }
        const QString mallName = SageSalesFormatter::mallShortName(state.m_mall);
        const QString errorLabel = SageSalesFormatter::mallErrorLabel(state.m_error.m_kind);
        errorMallLabels.append(SAGE_UI_SALES_SYNC_ERROR_MALL_FORMAT.arg(mallName, errorLabel));
        singleErrorText = SAGE_UI_SALES_SYNC_ERROR_FORMAT.arg(
            mallName, errorLabel, SageSalesFormatter::singleLineCause(state.m_error.m_cause));
    }
    if (errorMallLabels.size() == SAGE_SALES_MALL_COUNT_ONE) {
        return singleErrorText;
    }
    if (errorMallLabels.isEmpty()) {
        return QString();
    }
    return SAGE_UI_SALES_SYNC_ERRORS_FORMAT.arg(errorMallLabels.size())
        .arg(errorMallLabels.join(SAGE_UI_SALES_NAME_SEPARATOR));
}

std::optional<SageCafe24OrderPlaceSettingDto> SageDashboardController::orderPlaceSetting(SageMall mall) const
{
    if (mall != SAGE_ORDER_PLACE_SETTING_MALL) {
        return std::nullopt;
    }
    SageCafe24OrderPlaceSettingDto setting;
    setting.m_places = currentOrderPlaces();
    setting.m_isNaverLinked = m_settingsRepository.isLinked(SageMall::Naver);
    setting.m_isCoupangLinked = m_settingsRepository.isLinked(SageMall::Coupang);
    setting.m_hasFetchedSales =
        m_settingsRepository.isLinked(mall) && m_settingsRepository.lastSuccess(mall).has_value();
    return setting;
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
    for (const SageMallFetchWatcher& fetchWatcher : std::as_const(m_watchers)) {
        fetchWatcher.m_watcher->disconnect(this);
        fetchWatcher.m_watcher->cancel();
        fetchWatcher.m_watcher->deleteLater();
    }
    m_watchers.clear();
}

void SageDashboardController::changeOrderPlaces(const SageCafe24OrderPlaces& places)
{
    if (places == currentOrderPlaces()) {
        return;
    }
    cancelMallRequest(SAGE_ORDER_PLACE_SETTING_MALL);
    SageMallFetchState& state = mallState(SAGE_ORDER_PLACE_SETTING_MALL);
    if (m_settingsRepository.isLinked(state.m_mall) && !m_range.isEmpty()) {
        if (!isBusy()) {
            m_syncMode = SageSyncMode::Refresh;
        }
        state.m_requestState = SageMallRequestState::Pending;
        state.m_error = SageMallFetchErrorDto{};
        state.m_errorTime.reset();
        state.m_sales.reset();
    }
    startOrderPlaceChange(places);
    emitStateChanged();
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
    SageMallFetchErrorDto error;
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
        result.m_error = error;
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

SageOrderPlaceChangeResult
SageDashboardController::replaceOrderPlaces(const ISageMallSalesStore& salesStore,
                                            const ISageMallSettingsRepository& settingsRepository,
                                            const SageCafe24OrderPlaces& places)
{
    SageOrderPlaceChangeResult result;
    if (!salesStore.deleteStoredSales(SAGE_ORDER_PLACE_SETTING_MALL, result.m_error) ||
        !settingsRepository.saveCafe24OrderPlaces(places, result.m_error)) {
        return result;
    }
    result.m_isChanged = true;
    return result;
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
    const bool hadRefundUndeductibleMall = hasRefundUndeductibleMall();
    for (SageMallFetchState& state : m_mallStates) {
        state.m_error = SageMallFetchErrorDto{};
        state.m_errorTime.reset();
        state.m_canDeductAllRefunds = m_salesSource.canDeductAllRefunds(state.m_mall);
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
    if (hasRefundUndeductibleMall() != hadRefundUndeductibleMall) {
        emit refundUndeductibleMallChanged(hasRefundUndeductibleMall());
    }
}

void SageDashboardController::requestMall(SageMallFetchState& state)
{
    state.m_requestState = SageMallRequestState::Pending;
    if (state.m_mall == SAGE_ORDER_PLACE_SETTING_MALL && isOrderPlaceChanging()) {
        return;
    }
    SageSalesRequest request;
    request.m_mall = state.m_mall;
    request.m_range = m_range;

    QFutureWatcher<SageMallFetchResult>* watcher = new QFutureWatcher<SageMallFetchResult>(this);
    connect(watcher, &QFutureWatcher<SageMallFetchResult>::finished, this,
            [this, watcher]() { applyFetchResult(*watcher); });
    m_watchers.append(SageMallFetchWatcher{state.m_mall, watcher});
    const QFuture<SageMallFetchResult> future =
        QtConcurrent::run(&m_mallRequestPool, [&salesSource = m_salesSource, &settingsRepository = m_settingsRepository,
                                               request, fixedNow = m_fixedNow](QPromise<SageMallFetchResult>& promise) {
            fetchMall(promise, salesSource, settingsRepository, request, fixedNow);
        });
    watcher->setFuture(future);
    if (state.m_mall == SAGE_ORDER_PLACE_SETTING_MALL) {
        m_orderPlaceMallFetches.removeIf([](const QFuture<void>& fetch) { return fetch.isFinished(); });
        m_orderPlaceMallFetches.append(future);
    }
}

void SageDashboardController::cancelMallRequest(SageMall mall)
{
    for (const SageMallFetchWatcher& fetchWatcher : std::as_const(m_watchers)) {
        if (fetchWatcher.m_mall == mall) {
            fetchWatcher.m_watcher->disconnect(this);
            fetchWatcher.m_watcher->cancel();
            fetchWatcher.m_watcher->deleteLater();
        }
    }
    m_watchers.removeIf([mall](const SageMallFetchWatcher& fetchWatcher) { return fetchWatcher.m_mall == mall; });
}

void SageDashboardController::startOrderPlaceChange(const SageCafe24OrderPlaces& places)
{
    QList<QFuture<void>> pendingTasks = m_orderPlaceMallFetches;
    m_orderPlaceMallFetches.clear();
    pendingTasks.removeIf([](const QFuture<void>& task) { return task.isFinished(); });
    if (m_orderPlaceChangeWatcher != nullptr) {
        pendingTasks.append(m_orderPlaceChangeWatcher->future());
        m_orderPlaceChangeWatcher->disconnect(this);
        m_orderPlaceChangeWatcher->deleteLater();
    }
    m_requestedOrderPlaces = places;
    m_orderPlaceChangeWatcher = new QFutureWatcher<SageOrderPlaceChangeResult>(this);
    connect(m_orderPlaceChangeWatcher, &QFutureWatcher<SageOrderPlaceChangeResult>::finished, this,
            &SageDashboardController::onOrderPlaceChangeWatcherFinished);
    m_orderPlaceChangeWatcher->setFuture(
        QtFuture::whenAll(pendingTasks.begin(), pendingTasks.end())
            .then(&m_mallRequestPool, [&salesStore = m_salesStore, &settingsRepository = m_settingsRepository,
                                       places](const QList<QFuture<void>>&) {
                return replaceOrderPlaces(salesStore, settingsRepository, places);
            }));
}

void SageDashboardController::onOrderPlaceChangeWatcherFinished()
{
    const SageOrderPlaceChangeResult result = m_orderPlaceChangeWatcher->result();
    m_orderPlaceChangeWatcher->deleteLater();
    m_orderPlaceChangeWatcher = nullptr;
    m_requestedOrderPlaces.reset();

    SageMallFetchState& state = mallState(SAGE_ORDER_PLACE_SETTING_MALL);
    const bool isLinked = m_settingsRepository.isLinked(state.m_mall);
    if (!isLinked || m_range.isEmpty()) {
        state.m_requestState = isLinked ? SageMallRequestState::Skipped : SageMallRequestState::Unlinked;
        if (!result.m_isChanged) {
            qCWarning(sageUiLog).noquote()
                << SageSalesFormatter::joinedErrorText(result.m_error.m_cause, result.m_error.m_detail);
        }
    } else if (!result.m_isChanged) {
        state.m_requestState = SageMallRequestState::Failed;
        state.m_sales.reset();
        state.m_error = result.m_error;
        state.m_errorTime = currentDateTime();
        finishBatchIfDone();
    } else {
        requestMall(state);
    }
    emitStateChanged();
}

void SageDashboardController::applyFetchResult(QFutureWatcher<SageMallFetchResult>& watcher)
{
    m_watchers.removeIf(
        [&watcher](const SageMallFetchWatcher& fetchWatcher) { return fetchWatcher.m_watcher == &watcher; });
    watcher.deleteLater();
    if (!watcher.future().isResultReadyAt(SAGE_FIRST_INDEX)) {
        return;
    }

    const SageMallFetchResult result = watcher.result();
    SageMallFetchState& state = mallState(result.m_mall);
    state.m_lastSuccess = result.m_lastSuccess;
    if (result.m_isFetched) {
        state.m_requestState = SageMallRequestState::Succeeded;
        state.m_sales = result.m_sales;
        state.m_isVisitorsProvided = result.m_sales.m_isVisitorsProvided;
    } else {
        state.m_requestState = SageMallRequestState::Failed;
        state.m_sales.reset();
        state.m_error = result.m_error;
        state.m_errorTime = currentDateTime();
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

SageDashboardController::SageMallFetchState& SageDashboardController::mallState(SageMall mall)
{
    return m_mallStates[SAGE_MALLS.indexOf(mall)];
}

SageCafe24OrderPlaces SageDashboardController::currentOrderPlaces() const
{
    if (m_requestedOrderPlaces.has_value()) {
        return *m_requestedOrderPlaces;
    }
    return m_settingsRepository.cafe24OrderPlaces();
}

bool SageDashboardController::isOrderPlaceChanging() const
{
    return m_orderPlaceChangeWatcher != nullptr;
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
