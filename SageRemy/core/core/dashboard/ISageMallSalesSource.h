#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesRequest.h"

#include <QString>

#include <functional>

class ISageMallSalesSource
{
public:
    virtual ~ISageMallSalesSource() = default;

    virtual bool canDeductAllRefunds(SageMall mall) const = 0;
    virtual bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                                SageMallSalesDto& outSales, SageMallErrorKind& outErrorKind,
                                QString& outError) const = 0;
};
