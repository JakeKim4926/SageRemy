#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QString>
#include <QtTypes>

#include <optional>

struct SageMallFetchErrorDto
{
    SageMallErrorKind m_kind = SageMallErrorKind::Connection;
    QString m_cause{};
    QString m_detail{};
    QString m_request{};
    QString m_serverResponse{};
    SageMallServerResponseState m_serverResponseState = SageMallServerResponseState::Missing;
    std::optional<qint64> m_serverResponseBytes{};
};
