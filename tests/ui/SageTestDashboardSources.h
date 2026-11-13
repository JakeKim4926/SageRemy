#pragma once

#include "SageTestDashboardSales.h"
#include "core/dashboard/ISageMallSalesSource.h"
#include "core/dashboard/ISageMallSettingsRepository.h"
#include "core/dashboard/SageDashboardDefine.h"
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
#include <QThread>

#include <functional>
#include <optional>

enum class SageTestFetchBehavior
{
    Succeed,
    Fail,
    WaitForCancel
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
};

class SageTestMallSalesSource final : public ISageMallSalesSource
{
public:
    bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, QString& outError) const override
    {
        SageTestFetchBehavior behavior = SageTestFetchBehavior::Succeed;
        double shippingFeePerBin = 0.0;
        {
            const QMutexLocker locker(&m_mutex);
            m_requests.append(request);
            behavior = m_behaviors.value(request.m_mall, SageTestFetchBehavior::Succeed);
            shippingFeePerBin = m_shippingFeePerBin;
        }
        if (behavior == SageTestFetchBehavior::WaitForCancel) {
            while (!isCanceled()) {
                QThread::msleep(5);
            }
            outError = QStringLiteral("canceled");
            return false;
        }
        if (behavior == SageTestFetchBehavior::Fail) {
            outError = QStringLiteral("인증 만료 (HTTP 401)");
            return false;
        }
        const QList<SageMallSalesDto> monthSales = SageTestDashboardSales::designMonthSales();
        for (const SageMallSalesDto& sales : monthSales) {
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

    void setShippingFeePerBin(double shippingFee)
    {
        const QMutexLocker locker(&m_mutex);
        m_shippingFeePerBin = shippingFee;
    }

    QList<SageSalesRequest> requests() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_requests;
    }

private:
    mutable QMutex m_mutex{};
    QMap<SageMall, SageTestFetchBehavior> m_behaviors{};
    double m_shippingFeePerBin = 0.0;
    mutable QList<SageSalesRequest> m_requests{};
};
