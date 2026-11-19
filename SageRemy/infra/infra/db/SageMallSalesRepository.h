#pragma once

#include "core/dashboard/ISageMallSalesStore.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "infra/db/SageDbConfig.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QDate>
#include <QList>
#include <QString>

class SageMallSalesRepository : public ISageMallSalesStore
{
public:
    explicit SageMallSalesRepository(const SageDbConfig& config);

    bool selectDays(SageMall mall, const QDate& firstDate, const QDate& lastDate, QList<SageSalesDayDto>& outDays,
                    SageMallFetchErrorDto& outError) const;
    bool saveDays(SageMall mall, const QList<SageSalesDayDto>& days, SageMallFetchErrorDto& outError) const;
    bool deleteStoredSales(SageMall mall, SageMallFetchErrorDto& outError) const override;

private:
    SageDbConfig m_config{};
};
