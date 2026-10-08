#pragma once

#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesRequest.h"

#include <QString>

#include <functional>

class ISageMallSalesSource
{
public:
    virtual ~ISageMallSalesSource() = default;

    virtual bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                                SageMallSalesDto& outSales, QString& outError) const = 0;
};
