#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBinDto.h"

#include <QList>

struct SageMallSalesDto
{
    SageMall m_mall = SageMall::Naver;
    QList<SageSalesBinDto> m_currentBins{};
    QList<SageSalesBinDto> m_previousBins{};
    bool m_isVisitorsProvided = true;
};
