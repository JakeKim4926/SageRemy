#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "ui/widgets/SageBadge.h"

class SageMallStateStyle
{
public:
    static SageBadge::SageBadgeVariant badgeVariant(SageMallSalesState state);
};
