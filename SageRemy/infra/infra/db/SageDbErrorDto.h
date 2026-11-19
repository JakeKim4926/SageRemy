#pragma once

#include "core/dashboard/SageSalesFormatter.h"

#include <QString>

struct SageDbErrorDto
{
    QString m_cause{};
    QString m_detail{};
};

inline SageDbErrorDto dbError(const QString& cause, const QString& detail)
{
    SageDbErrorDto error;
    error.m_cause = cause;
    error.m_detail = detail;
    return error;
}

inline QString dbErrorLine(const SageDbErrorDto& error)
{
    return SageSalesFormatter::joinedErrorText(error.m_cause, error.m_detail);
}
