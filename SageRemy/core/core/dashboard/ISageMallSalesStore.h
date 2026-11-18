#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"

#include <QString>

class ISageMallSalesStore
{
public:
    virtual ~ISageMallSalesStore() = default;

    virtual bool deleteStoredSales(SageMall mall, SageMallFetchErrorDto& outError) const = 0;
};
