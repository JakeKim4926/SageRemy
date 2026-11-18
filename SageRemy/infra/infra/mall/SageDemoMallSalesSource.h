#pragma once

#include "core/dashboard/ISageMallSalesSource.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesRequest.h"

#include <QDate>
#include <QDateTime>

#include <functional>

class SageMallSettingsRepository;

class SageDemoMallSalesSource : public ISageMallSalesSource
{
public:
    SageDemoMallSalesSource(const SageMallSettingsRepository& settingsRepository,
                            const std::function<QDateTime()>& currentDateTime);

    bool canDeductAllRefunds(SageMall mall) const override;
    bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, SageMallFetchErrorDto& outError) const override;

    SageMallSalesDto demoSales(const SageSalesRequest& request) const;
    int responseDelayMs(SageMall mall) const;

private:
    QDate kstToday() const;
    SageMallSalesDto demoSalesAt(const SageSalesRequest& request, const QDate& referenceDate) const;
    static void waitForCancel(const std::function<bool()>& isCanceled);

private:
    const SageMallSettingsRepository& m_settingsRepository;
    std::function<QDateTime()> m_currentDateTime{};
};
