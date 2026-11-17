#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QList>
#include <QString>

#include <functional>

class ISageMallHourlySalesSource
{
public:
    virtual ~ISageMallHourlySalesSource() = default;

    virtual bool canProvideVisitors() const = 0;
    virtual bool canDeductAllRefunds() const = 0;
    virtual bool fetchHourlySales(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                                  QList<SageSalesDayDto>& outDays, SageMallErrorKind& outErrorKind,
                                  QString& outError) const = 0;
};
