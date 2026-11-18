#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QString>

struct SageMallFetchErrorDto
{
    SageMallErrorKind m_kind = SageMallErrorKind::Connection;
    QString m_cause{};
    QString m_detail{};
    QString m_request{};
    QString m_serverResponse{};
};
