#include "infra/mall/SageMallSalesSourceRouter.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallSettingsRepository.h"

SageMallSalesSourceRouter::SageMallSalesSourceRouter(const ISageMallSalesSource& demoSource,
                                                     const QMap<SageMall, const ISageMallSalesSource*>& mallSources,
                                                     const SageMallSettingsRepository& settingsRepository)
    : m_demoSource(demoSource)
    , m_mallSources(mallSources)
    , m_settingsRepository(settingsRepository)
{
}

bool SageMallSalesSourceRouter::fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                                               SageMallSalesDto& outSales, QString& outError) const
{
    const SageMall mall = request.m_mall;
    if (m_settingsRepository.demoState(mall) != SageMallDemoState::Unlinked) {
        return m_demoSource.fetchMallSales(request, isCanceled, outSales, outError);
    }

    const ISageMallSalesSource* mallSource = m_mallSources.value(mall, nullptr);
    if (mallSource != nullptr && m_settingsRepository.hasRequiredCredentials(mall)) {
        return mallSource->fetchMallSales(request, isCanceled, outSales, outError);
    }

    outError = SAGE_MALL_ERROR_UNLINKED.arg(mallSectionName(mall));
    return false;
}
