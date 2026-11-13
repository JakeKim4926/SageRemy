#pragma once

#include "core/dashboard/SageDashboardDefine.h"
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
class ISageMallSettingsRepository;
class QThreadPool;

struct SageMallFetchResult
{
    SageMall m_mall = SageMall::Naver;
    bool m_isFetched = false;
    SageMallSalesDto m_sales{};
    QString m_errorCause{};
    std::optional<QDateTime> m_lastSuccess{};
};

class SageDashboardController : public QObject
{
    Q_OBJECT

public:
    SageDashboardController(const ISageMallSalesSource& salesSource,
                            const ISageMallSettingsRepository& settingsRepository, QThreadPool& mallRequestPool,
                            QObject* parent = nullptr);

    void setFixedNow(const QDateTime& now);
    SageSalesMetric metric() const;
    SageSalesBasis salesBasis() const;
    QString settingsFilePath() const;
    QList<SageMallSalesDto> salesList() const;
    QList<SageMallSalesStatusDto> statuses() const;
    bool isBusy() const;
    QString syncText() const;
    QString statusText() const;

    void start(const SageSalesPeriodRange& range);
    void changePeriod(const SageSalesPeriodRange& range);
    void refresh(const SageSalesPeriodRange& range);
    void cancelRequests();

signals:
    void stateChanged();
    void statusTextChanged(const QString& text);

public slots:
    void setMetric(SageSalesMetric metric);
    void setSalesBasis(const SageSalesBasis& basis);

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
        QString m_errorCause{};
        std::optional<QDateTime> m_lastSuccess{};
    };

    static void fetchMall(QPromise<SageMallFetchResult>& promise, const ISageMallSalesSource& salesSource,
                          const ISageMallSettingsRepository& settingsRepository, const SageSalesRequest& request,
                          const QDateTime& fixedNow);
    static void writeSalesBasis(const ISageMallSettingsRepository& settingsRepository, const SageSalesBasis& basis);
    void saveSalesBasis();
    void requestAll(SageSyncMode mode, bool isKeepingValues);
    void requestMall(SageMallFetchState& state);
    void applyFetchResult(QFutureWatcher<SageMallFetchResult>& watcher);
    void finishBatchIfDone();
    void emitStateChanged();
    QDateTime currentDateTime() const;
    SageMallSalesState displayState(const SageMallFetchState& state) const;
    bool isNotProvided(const SageMallFetchState& state) const;
    int countRequestState(SageMallRequestState requestState) const;
    int linkedMallCount() const;
    QString syncTimeText() const;
    QString settingsFileName() const;

private:
    const ISageMallSalesSource& m_salesSource;
    const ISageMallSettingsRepository& m_settingsRepository;
    QThreadPool& m_mallRequestPool;
    QList<SageMallFetchState> m_mallStates{};
    QList<QFutureWatcher<SageMallFetchResult>*> m_watchers{};
    SageSalesMetric m_metric = SageSalesMetric::Revenue;
    SageSalesBasis m_salesBasis{};
    QFuture<void> m_basisSaveFuture{};
    SageSalesPeriodRange m_range{};
    SageSyncMode m_syncMode = SageSyncMode::FirstLoad;
    std::optional<QDateTime> m_lastSyncTime{};
    QDateTime m_fixedNow{};
};
