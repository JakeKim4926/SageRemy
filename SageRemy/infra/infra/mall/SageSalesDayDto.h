#pragma once

#include "core/dashboard/SageSalesBinDto.h"

#include <QDate>
#include <QList>

struct SageSalesDayDto
{
    QDate m_date{};
    QList<SageSalesBinDto> m_hourBins{};
    bool m_isVisitorsProvided = true;
};
