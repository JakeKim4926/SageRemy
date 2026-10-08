#pragma once

#include "core/dashboard/ISageMallSalesSource.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesRequest.h"

#include <QDate>
#include <QString>

#include <functional>

class SageMallSettingsRepository;

class SageDemoMallSalesSource : public ISageMallSalesSource
{
public:
    SageDemoMallSalesSource(const SageMallSettingsRepository& settingsRepository, const QDate& referenceDate);

    bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, QString& outError) const override;

    SageMallSalesDto demoSales(const SageSalesRequest& request) const;
    int responseDelayMs(SageMall mall) const;

private:
    static bool waitForResponse(int delayMs, const std::function<bool()>& isCanceled);
    static void waitForCancel(const std::function<bool()>& isCanceled);

private:
    const SageMallSettingsRepository& m_settingsRepository;
    QDate m_referenceDate{};
};
