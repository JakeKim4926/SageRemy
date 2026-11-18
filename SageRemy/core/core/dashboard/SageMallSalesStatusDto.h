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
    QString m_errorDetail{};
    QString m_errorRequest{};
    QString m_errorServerResponse{};
    std::optional<QDateTime> m_errorTime{};
    std::optional<QDateTime> m_lastSuccess{};
    bool m_canDeductAllRefunds = true;
};
