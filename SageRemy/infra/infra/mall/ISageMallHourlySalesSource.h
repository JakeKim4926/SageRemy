#pragma once

#include "core/dashboard/SageMallFetchErrorDto.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QList>

#include <functional>

class ISageMallHourlySalesSource
{
public:
    virtual ~ISageMallHourlySalesSource() = default;

    virtual bool canProvideVisitors() const = 0;
    virtual bool canDeductAllRefunds() const = 0;
    virtual bool fetchHourlySales(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                                  QList<SageSalesDayDto>& outDays, SageMallFetchErrorDto& outError) const = 0;
};
