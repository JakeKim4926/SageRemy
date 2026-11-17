#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QString>

class ISageMallSalesStore
{
public:
    virtual ~ISageMallSalesStore() = default;

    virtual bool deleteStoredSales(SageMall mall, QString& outError) const = 0;
};
