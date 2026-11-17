#pragma once

#include "infra/mall/SageMallDefine.h"

#include <QDate>
#include <QDateTime>
#include <QTime>

#include <functional>

namespace SageTestMallSales {

inline std::function<bool()> notCanceled()
{
    return []() { return false; };
}

inline QDateTime kstDateTime(const QDate& date, const QTime& time)
{
    return QDateTime(date, time, kstTimeZone());
}

inline QDateTime testUntil()
{
    return kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5));
}

inline QDateTime pastUntil()
{
    return kstDateTime(QDate(2026, 10, 25), QTime(9, 0));
}

}
