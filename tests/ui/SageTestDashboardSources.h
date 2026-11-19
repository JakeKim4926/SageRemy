#pragma once

#include "SageTestDashboardSales.h"
#include "core/dashboard/ISageMallSalesSource.h"
#include "core/dashboard/ISageMallSalesStore.h"
#include "core/dashboard/ISageMallSettingsRepository.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesRequest.h"

#include <QDateTime>
#include <QList>
#include <QMap>
#include <QMutex>
#include <QMutexLocker>
#include <QString>
#include <QStringList>
#include <QThread>
#include <QtTypes>

#include <functional>
#include <optional>
#include <utility>

enum class SageTestFetchBehavior
{
    Succeed,
    Fail,
    WaitForCancel,
    FinishLateAfterCancel
};

class SageTestEventLog
{
public:
    void append(const QString& event) const
    {
        const QMutexLocker locker(&m_mutex);
        m_events.append(event);
    }

    QStringList events() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_events;
    }

private:
    mutable QMutex m_mutex{};
    mutable QStringList m_events{};
};

class SageTestMallSettingsRepository final : public ISageMallSettingsRepository
{
public:
    QString filePath() const override
    {
        return m_filePath;
    }

    bool isLinked(SageMall mall) const override
    {
        const QMutexLocker locker(&m_mutex);
        return !m_unlinkedMalls.contains(mall);
    }

    std::optional<QDateTime> lastSuccess(SageMall mall) const override
    {
        const QMutexLocker locker(&m_mutex);
        if (!m_lastSuccessTimes.contains(mall)) {
            return std::nullopt;
        }
        return m_lastSuccessTimes.value(mall);
    }

    bool saveLastSuccess(SageMall mall, const QDateTime& successTime, QString& outError) const override
    {
        Q_UNUSED(outError)
        const QMutexLocker locker(&m_mutex);
        m_lastSuccessTimes.insert(mall, successTime);
        m_savedMalls.append(mall);
        return true;
    }

    SageSalesBasis salesBasis() const override
    {
        const QMutexLocker locker(&m_mutex);
        return m_salesBasis;
    }

    bool saveSalesBasis(const SageSalesBasis& basis, QString& outError) const override
    {
        Q_UNUSED(outError)
        const QMutexLocker locker(&m_mutex);
        m_salesBasis = basis;
        ++m_salesBasisSaveCount;
        return true;
    }

    SageCafe24OrderPlaces cafe24OrderPlaces() const override
    {
        const QMutexLocker locker(&m_mutex);
        return m_cafe24OrderPlaces;
    }

    bool saveCafe24OrderPlaces(const SageCafe24OrderPlaces& places, SageMallFetchErrorDto& outError) const override
    {
        const QMutexLocker locker(&m_mutex);
        if (m_eventLog != nullptr) {
            m_eventLog->append(QStringLiteral("save order places"));
        }
        ++m_cafe24OrderPlacesSaveCount;
        if (m_isCafe24OrderPlacesSaveFailing) {
            outError.m_cause = QStringLiteral("설정 파일 저장 실패.");
            outError.m_detail = QStringLiteral("File=/settings/sageremy.ini");
            return false;
        }
        m_cafe24OrderPlaces = places;
        return true;
    }

    int cafe24OrderPlacesSaveCount() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_cafe24OrderPlacesSaveCount;
    }

    void setCafe24OrderPlacesSaveFailing(bool isFailing)
    {
        const QMutexLocker locker(&m_mutex);
        m_isCafe24OrderPlacesSaveFailing = isFailing;
    }

    void setEventLog(const SageTestEventLog* eventLog)
    {
        const QMutexLocker locker(&m_mutex);
        m_eventLog = eventLog;
    }

    void setCafe24OrderPlaces(const SageCafe24OrderPlaces& places)
    {
        const QMutexLocker locker(&m_mutex);
        m_cafe24OrderPlaces = places;
    }

    void setSalesBasis(const SageSalesBasis& basis)
    {
        const QMutexLocker locker(&m_mutex);
        m_salesBasis = basis;
    }

    int salesBasisSaveCount() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_salesBasisSaveCount;
    }

    void setUnlinkedMalls(const QList<SageMall>& malls)
    {
        const QMutexLocker locker(&m_mutex);
        m_unlinkedMalls = malls;
    }

    void setLastSuccess(SageMall mall, const QDateTime& successTime)
    {
        const QMutexLocker locker(&m_mutex);
        m_lastSuccessTimes.insert(mall, successTime);
    }

    QList<SageMall> savedMalls() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_savedMalls;
    }

    QString m_filePath = QStringLiteral("/settings/Sage/SageRemy/sageremy.ini");

private:
    mutable QMutex m_mutex{};
    QList<SageMall> m_unlinkedMalls{};
    mutable QMap<SageMall, QDateTime> m_lastSuccessTimes{};
    mutable QList<SageMall> m_savedMalls{};
    mutable SageSalesBasis m_salesBasis{};
    mutable int m_salesBasisSaveCount = 0;
    mutable SageCafe24OrderPlaces m_cafe24OrderPlaces{};
    mutable int m_cafe24OrderPlacesSaveCount = 0;
    bool m_isCafe24OrderPlacesSaveFailing = false;
    const SageTestEventLog* m_eventLog = nullptr;
};

class SageTestMallSalesStore final : public ISageMallSalesStore
{
public:
    bool deleteStoredSales(SageMall mall, SageMallFetchErrorDto& outError) const override
    {
        const QMutexLocker locker(&m_mutex);
        if (m_eventLog != nullptr) {
            m_eventLog->append(QStringLiteral("delete %1").arg(mallSectionName(mall)));
        }
        m_deletedMalls.append(mall);
        if (m_isFailing) {
            outError.m_cause = QStringLiteral("매출 기록 파일을 열 수 없습니다.");
            outError.m_detail = QStringLiteral("DBPath=/data/sageremy.db, Error=disk I/O error");
            return false;
        }
        return true;
    }

    void setFailing(bool isFailing)
    {
        const QMutexLocker locker(&m_mutex);
        m_isFailing = isFailing;
    }

    void setEventLog(const SageTestEventLog* eventLog)
    {
        const QMutexLocker locker(&m_mutex);
        m_eventLog = eventLog;
    }

    QList<SageMall> deletedMalls() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_deletedMalls;
    }

private:
    mutable QMutex m_mutex{};
    mutable QList<SageMall> m_deletedMalls{};
    bool m_isFailing = false;
    const SageTestEventLog* m_eventLog = nullptr;
};

class SageTestMallSalesSource final : public ISageMallSalesSource
{
public:
    bool canDeductAllRefunds(SageMall mall) const override
    {
        const QMutexLocker locker(&m_mutex);
        return !m_refundUndeductibleMalls.contains(mall);
    }

    bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, SageMallFetchErrorDto& outError) const override
    {
        outError = SageMallFetchErrorDto{};
        {
            const QMutexLocker locker(&m_mutex);
            outError.m_kind = m_errorKinds.value(request.m_mall, SageMallErrorKind::Connection);
        }
        const SageTestEventLog* eventLog = nullptr;
        {
            const QMutexLocker locker(&m_mutex);
            eventLog = m_eventLog;
        }
        if (eventLog != nullptr) {
            eventLog->append(QStringLiteral("fetch start %1").arg(mallSectionName(request.m_mall)));
        }
        const bool isFetched = fetchTestSales(request, isCanceled, outSales, outError);
        if (eventLog != nullptr) {
            eventLog->append(QStringLiteral("fetch end %1").arg(mallSectionName(request.m_mall)));
        }
        return isFetched;
    }

    void setEventLog(const SageTestEventLog* eventLog)
    {
        const QMutexLocker locker(&m_mutex);
        m_eventLog = eventLog;
    }

    bool fetchTestSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, SageMallFetchErrorDto& outError) const
    {
        SageTestFetchBehavior behavior = SageTestFetchBehavior::Succeed;
        double shippingFeePerBin = 0.0;
        QList<SageMallSalesDto> fetchedSales;
        QString failureCause;
        QString failureDetail;
        QString failureRequest;
        QString failureServerResponse;
        SageMallServerResponseState failureServerResponseState = SageMallServerResponseState::Missing;
        std::optional<qint64> failureServerResponseBytes;
        {
            const QMutexLocker locker(&m_mutex);
            m_requests.append(request);
            behavior = m_behaviors.value(request.m_mall, SageTestFetchBehavior::Succeed);
            shippingFeePerBin = m_shippingFeePerBin;
            fetchedSales = m_salesList.value_or(SageTestDashboardSales::designMonthSales());
            failureCause = m_failureCauses.value(request.m_mall, QStringLiteral("인증 만료 (HTTP 401)"));
            failureDetail = m_failureDetails.value(request.m_mall);
            failureRequest = m_failureRequests.value(request.m_mall);
            failureServerResponse = m_failureServerResponses.value(request.m_mall);
            failureServerResponseState =
                m_failureServerResponseStates.value(request.m_mall, SageMallServerResponseState::Missing);
            failureServerResponseBytes = m_failureServerResponseBytes.value(request.m_mall);
        }
        if (behavior == SageTestFetchBehavior::WaitForCancel ||
            behavior == SageTestFetchBehavior::FinishLateAfterCancel) {
            while (!isCanceled()) {
                QThread::msleep(5);
            }
            if (behavior == SageTestFetchBehavior::FinishLateAfterCancel) {
                QThread::msleep(300);
            }
            outError.m_cause = QStringLiteral("canceled");
            return false;
        }
        if (behavior == SageTestFetchBehavior::Fail) {
            outError.m_cause = failureCause;
            outError.m_detail = failureDetail;
            outError.m_request = failureRequest;
            outError.m_serverResponse = failureServerResponse;
            outError.m_serverResponseState = failureServerResponseState;
            outError.m_serverResponseBytes = failureServerResponseBytes;
            return false;
        }
        for (const SageMallSalesDto& sales : std::as_const(fetchedSales)) {
            if (sales.m_mall == request.m_mall) {
                outSales = sales;
            }
        }
        for (SageSalesBinDto& bin : outSales.m_currentBins) {
            bin.m_shippingFee = shippingFeePerBin;
        }
        for (SageSalesBinDto& bin : outSales.m_previousBins) {
            bin.m_shippingFee = shippingFeePerBin;
        }
        return true;
    }

    void setBehavior(SageMall mall, SageTestFetchBehavior behavior)
    {
        const QMutexLocker locker(&m_mutex);
        m_behaviors.insert(mall, behavior);
    }

    void setAllBehaviors(SageTestFetchBehavior behavior)
    {
        for (const SageMall mall : SAGE_MALLS) {
            setBehavior(mall, behavior);
        }
    }

    void setFailureCause(SageMall mall, const QString& failureCause)
    {
        const QMutexLocker locker(&m_mutex);
        m_failureCauses.insert(mall, failureCause);
    }

    void setFailureDetail(SageMall mall, const QString& detail)
    {
        const QMutexLocker locker(&m_mutex);
        m_failureDetails.insert(mall, detail);
    }

    void setFailureRequest(SageMall mall, const QString& request)
    {
        const QMutexLocker locker(&m_mutex);
        m_failureRequests.insert(mall, request);
    }

    void setFailureServerResponse(SageMall mall, const QString& serverResponse)
    {
        const QMutexLocker locker(&m_mutex);
        m_failureServerResponses.insert(mall, serverResponse);
        m_failureServerResponseStates.insert(mall, SageMallServerResponseState::Raw);
    }

    void setFailureServerResponseState(SageMall mall, SageMallServerResponseState state,
                                       const std::optional<qint64>& bytes)
    {
        const QMutexLocker locker(&m_mutex);
        m_failureServerResponseStates.insert(mall, state);
        m_failureServerResponseBytes.insert(mall, bytes);
    }

    void setErrorKind(SageMall mall, SageMallErrorKind errorKind)
    {
        const QMutexLocker locker(&m_mutex);
        m_errorKinds.insert(mall, errorKind);
    }

    void setRefundUndeductibleMalls(const QList<SageMall>& malls)
    {
        const QMutexLocker locker(&m_mutex);
        m_refundUndeductibleMalls = malls;
    }

    void setShippingFeePerBin(double shippingFee)
    {
        const QMutexLocker locker(&m_mutex);
        m_shippingFeePerBin = shippingFee;
    }

    void setSalesList(const QList<SageMallSalesDto>& salesList)
    {
        const QMutexLocker locker(&m_mutex);
        m_salesList = salesList;
    }

    QList<SageSalesRequest> requests() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_requests;
    }

private:
    mutable QMutex m_mutex{};
    QMap<SageMall, SageTestFetchBehavior> m_behaviors{};
    QMap<SageMall, SageMallErrorKind> m_errorKinds{};
    QMap<SageMall, QString> m_failureCauses{};
    QMap<SageMall, QString> m_failureDetails{};
    QMap<SageMall, QString> m_failureRequests{};
    QMap<SageMall, QString> m_failureServerResponses{};
    QMap<SageMall, SageMallServerResponseState> m_failureServerResponseStates{};
    QMap<SageMall, std::optional<qint64>> m_failureServerResponseBytes{};
    QList<SageMall> m_refundUndeductibleMalls{};
    double m_shippingFeePerBin = 0.0;
    std::optional<QList<SageMallSalesDto>> m_salesList{};
    mutable QList<SageSalesRequest> m_requests{};
    const SageTestEventLog* m_eventLog = nullptr;
};
