#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"

#include <QDate>
#include <QDateTime>
#include <QTimeZone>

#include <algorithm>

struct SageHourlySalesRequest
{
    SageMall m_mall = SageMall::Naver;
    QDate m_firstDate{};
    QDate m_lastDate{};
    QDateTime m_until{};
};

inline QDateTime dayWindowEnd(const QDate& date, const QDateTime& until)
{
    const QTimeZone kstZone = kstTimeZone();
    return std::min(date.endOfDay(kstZone), until.toTimeZone(kstZone));
}
