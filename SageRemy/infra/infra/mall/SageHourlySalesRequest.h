#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QDate>

struct SageHourlySalesRequest
{
    SageMall m_mall = SageMall::Naver;
    QDate m_firstDate{};
    QDate m_lastDate{};
};
