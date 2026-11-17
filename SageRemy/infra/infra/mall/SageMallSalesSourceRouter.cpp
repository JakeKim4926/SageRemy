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

bool SageMallSalesSourceRouter::canDeductAllRefunds(SageMall mall) const
{
    const ISageMallSalesSource* mallSource = findLinkedMallSource(mall);
    if (mallSource == nullptr) {
        return m_demoSource.canDeductAllRefunds(mall);
    }
    return mallSource->canDeductAllRefunds(mall);
}

bool SageMallSalesSourceRouter::fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                                               SageMallSalesDto& outSales, SageMallErrorKind& outErrorKind,
                                               QString& outError) const
{
    outErrorKind = SageMallErrorKind::Connection;
    const SageMall mall = request.m_mall;
    if (m_settingsRepository.demoState(mall) != SageMallDemoState::Unlinked) {
        return m_demoSource.fetchMallSales(request, isCanceled, outSales, outErrorKind, outError);
    }

    const ISageMallSalesSource* mallSource = findLinkedMallSource(mall);
    if (mallSource != nullptr) {
        return mallSource->fetchMallSales(request, isCanceled, outSales, outErrorKind, outError);
    }

    outError = SAGE_MALL_ERROR_UNLINKED.arg(mallSectionName(mall));
    return false;
}

const ISageMallSalesSource* SageMallSalesSourceRouter::findLinkedMallSource(SageMall mall) const
{
    if (m_settingsRepository.demoState(mall) != SageMallDemoState::Unlinked) {
        return nullptr;
    }
    const ISageMallSalesSource* mallSource = m_mallSources.value(mall, nullptr);
    if (mallSource == nullptr || !m_settingsRepository.hasRequiredCredentials(mall)) {
        return nullptr;
    }
    return mallSource;
}
