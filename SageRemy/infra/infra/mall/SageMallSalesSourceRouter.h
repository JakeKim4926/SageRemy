#pragma once

#include "core/dashboard/ISageMallSalesSource.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesRequest.h"

#include <QMap>
#include <QString>

#include <functional>

class SageMallSettingsRepository;

class SageMallSalesSourceRouter : public ISageMallSalesSource
{
public:
    SageMallSalesSourceRouter(const ISageMallSalesSource& demoSource,
                              const QMap<SageMall, const ISageMallSalesSource*>& mallSources,
                              const SageMallSettingsRepository& settingsRepository);

    bool canDeductAllRefunds(SageMall mall) const override;
    bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, SageMallErrorKind& outErrorKind, QString& outError) const override;

private:
    const ISageMallSalesSource* findLinkedMallSource(SageMall mall) const;

private:
    const ISageMallSalesSource& m_demoSource;
    QMap<SageMall, const ISageMallSalesSource*> m_mallSources{};
    const SageMallSettingsRepository& m_settingsRepository;
};
