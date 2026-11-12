#pragma once

#include "core/dashboard/ISageMallSalesSource.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QList>
#include <QString>

#include <functional>

class ISageMallHourlySalesSource : public ISageMallSalesSource
{
public:
    ~ISageMallHourlySalesSource() override = default;

    virtual bool fetchHourlySales(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                                  QList<SageSalesDayDto>& outDays, QString& outError) const = 0;
};
