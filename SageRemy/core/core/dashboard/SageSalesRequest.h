#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesPeriodRange.h"

struct SageSalesRequest
{
    SageMall m_mall = SageMall::Naver;
    SageSalesPeriodRange m_range{};
};
