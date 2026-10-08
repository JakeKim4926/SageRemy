#include "ui/style/SageMallStateStyle.h"

SageBadge::SageBadgeVariant SageMallStateStyle::badgeVariant(SageMallSalesState state)
{
    switch (state) {
    case SageMallSalesState::Normal:
        return SageBadge::SageBadgeVariant::Neutral;
    case SageMallSalesState::Loading:
    case SageMallSalesState::Refreshing:
        return SageBadge::SageBadgeVariant::Loading;
    case SageMallSalesState::Error:
        return SageBadge::SageBadgeVariant::Error;
    case SageMallSalesState::Unlinked:
        return SageBadge::SageBadgeVariant::Unlinked;
    case SageMallSalesState::NotProvided:
        return SageBadge::SageBadgeVariant::NotProvided;
    }
    return SageBadge::SageBadgeVariant::Neutral;
}
