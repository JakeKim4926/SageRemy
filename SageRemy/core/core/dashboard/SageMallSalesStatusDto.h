#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QDateTime>
#include <QString>

#include <optional>

struct SageMallSalesStatusDto
{
    SageMall m_mall = SageMall::Naver;
    SageMallSalesState m_state = SageMallSalesState::Normal;
    SageMallErrorKind m_errorKind = SageMallErrorKind::Connection;
    QString m_errorCause{};
    std::optional<QDateTime> m_lastSuccess{};
    bool m_canDeductAllRefunds = true;
};
