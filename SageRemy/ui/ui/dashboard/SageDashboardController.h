#pragma once

#include "core/dashboard/SageCafe24OrderPlaceSettingDto.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesRequest.h"

#include <QDateTime>
#include <QFuture>
#include <QFutureWatcher>
#include <QList>
#include <QObject>
#include <QPromise>
#include <QString>

#include <optional>

class ISageMallSalesSource;
class ISageMallSalesStore;
class ISageMallSettingsRepository;
class QThreadPool;

struct SageMallFetchResult
{
    SageMall m_mall = SageMall::Naver;
    bool m_isFetched = false;
    SageMallSalesDto m_sales{};
    SageMallFetchErrorDto m_error{};
    std::optional<QDateTime> m_lastSuccess{};
};

struct SageOrderPlaceChangeResult
{
    bool m_isChanged = false;
    SageMallFetchErrorDto m_error{};
};

class SageDashboardController : public QObject
{
    Q_OBJECT

public:
    SageDashboardController(const ISageMallSalesSource& salesSource,
                            const ISageMallSettingsRepository& settingsRepository,
                            const ISageMallSalesStore& salesStore, QThreadPool& mallRequestPool,
                            QObject* parent = nullptr);

    void setFixedNow(const QDateTime& now);
    SageSalesMetric metric() const;
    SageSalesBasis salesBasis() const;
    QString settingsFilePath() const;
    QList<SageMallSalesDto> salesList() const;
    QList<SageMallSalesStatusDto> statuses() const;
    QList<SageMallSalesStatusDto> errorStatuses() const;
    bool hasRefundUndeductibleMall() const;
    bool isBusy() const;
    QString syncText() const;
    QDateTime errorReportTime() const;
    QString statusText() const;
    std::optional<SageCafe24OrderPlaceSettingDto> orderPlaceSetting(SageMall mall) const;

    void start(const SageSalesPeriodRange& range);
    void changePeriod(const SageSalesPeriodRange& range);
    void refresh(const SageSalesPeriodRange& range);
    void cancelRequests();
    void changeOrderPlaces(const SageCafe24OrderPlaces& places);

signals:
    void stateChanged();
    void statusTextChanged(const QString& text);
    void refundUndeductibleMallChanged(bool hasRefundUndeductibleMall);

public slots:
    void setMetric(SageSalesMetric metric);
    void setSalesBasis(const SageSalesBasis& basis);

private slots:
    void onOrderPlaceChangeWatcherFinished();

private:
    enum class SageSyncMode
    {
        FirstLoad,
        Refresh,
        PeriodChange
    };

    enum class SageMallRequestState
    {
        Unlinked,
        Pending,
        Succeeded,
        Failed,
        Skipped
    };

    struct SageMallFetchState
    {
        SageMall m_mall = SageMall::Naver;
        SageMallRequestState m_requestState = SageMallRequestState::Unlinked;
        std::optional<SageMallSalesDto> m_sales{};
        bool m_isVisitorsProvided = true;
        bool m_canDeductAllRefunds = true;
        SageMallFetchErrorDto m_error{};
        std::optional<QDateTime> m_errorTime{};
        std::optional<QDateTime> m_lastSuccess{};
    };

    struct SageMallFetchWatcher
    {
        SageMall m_mall = SageMall::Naver;
        QFutureWatcher<SageMallFetchResult>* m_watcher = nullptr;
    };

    static void fetchMall(QPromise<SageMallFetchResult>& promise, const ISageMallSalesSource& salesSource,
                          const ISageMallSettingsRepository& settingsRepository, const SageSalesRequest& request,
                          const QDateTime& fixedNow);
    static void writeSalesBasis(const ISageMallSettingsRepository& settingsRepository, const SageSalesBasis& basis);
    static SageOrderPlaceChangeResult replaceOrderPlaces(const ISageMallSalesStore& salesStore,
                                                         const ISageMallSettingsRepository& settingsRepository,
                                                         const SageCafe24OrderPlaces& places);
    void saveSalesBasis();
    void requestAll(SageSyncMode mode, bool isKeepingValues);
    void requestMall(SageMallFetchState& state);
    void cancelMallRequest(SageMall mall);
    void startOrderPlaceChange(const SageCafe24OrderPlaces& places);
    void applyFetchResult(QFutureWatcher<SageMallFetchResult>& watcher);
    void finishBatchIfDone();
    void emitStateChanged();
    QDateTime currentDateTime() const;
    SageMallFetchState& mallState(SageMall mall);
    SageCafe24OrderPlaces currentOrderPlaces() const;
    bool isOrderPlaceChanging() const;
    SageMallSalesState displayState(const SageMallFetchState& state) const;
    bool isNotProvided(const SageMallFetchState& state) const;
    int countRequestState(SageMallRequestState requestState) const;
    int linkedMallCount() const;
    QString syncTimeText() const;
    QString settingsFileName() const;
    QString errorStatusText() const;

private:
    const ISageMallSalesSource& m_salesSource;
    const ISageMallSettingsRepository& m_settingsRepository;
    const ISageMallSalesStore& m_salesStore;
    QThreadPool& m_mallRequestPool;
    QList<SageMallFetchState> m_mallStates{};
    QList<SageMallFetchWatcher> m_watchers{};
    QList<QFuture<void>> m_orderPlaceMallFetches{};
    QFutureWatcher<SageOrderPlaceChangeResult>* m_orderPlaceChangeWatcher = nullptr;
    std::optional<SageCafe24OrderPlaces> m_requestedOrderPlaces{};
    SageSalesMetric m_metric = SageSalesMetric::Revenue;
    SageSalesBasis m_salesBasis{};
    QFuture<void> m_basisSaveFuture{};
    SageSalesPeriodRange m_range{};
    SageSyncMode m_syncMode = SageSyncMode::FirstLoad;
    std::optional<QDateTime> m_lastSyncTime{};
    QDateTime m_fixedNow{};
};
