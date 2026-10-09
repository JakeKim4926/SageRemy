#pragma once

#include "core/dashboard/ISageMallSalesSource.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesRequest.h"

#include <QDate>
#include <QDateTime>
#include <QString>

#include <functional>

class SageMallSettingsRepository;

class SageDemoMallSalesSource : public ISageMallSalesSource
{
public:
    SageDemoMallSalesSource(const SageMallSettingsRepository& settingsRepository,
                            const std::function<QDateTime()>& currentDateTime);

    bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, QString& outError) const override;

    SageMallSalesDto demoSales(const SageSalesRequest& request) const;
    int responseDelayMs(SageMall mall) const;

private:
    SageMallSalesDto demoSalesAt(const SageSalesRequest& request, const QDate& referenceDate) const;
    static bool waitForResponse(int delayMs, const std::function<bool()>& isCanceled);
    static void waitForCancel(const std::function<bool()>& isCanceled);

private:
    const SageMallSettingsRepository& m_settingsRepository;
    std::function<QDateTime()> m_currentDateTime{};
};
