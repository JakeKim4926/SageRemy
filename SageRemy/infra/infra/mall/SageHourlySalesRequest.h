#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QDate>
#include <QDateTime>

struct SageHourlySalesRequest
{
    SageMall m_mall = SageMall::Naver;
    QDate m_firstDate{};
    QDate m_lastDate{};
    QDateTime m_until{};
};
