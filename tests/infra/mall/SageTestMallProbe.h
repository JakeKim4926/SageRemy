#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallProbeReport.h"

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QTime>

namespace SageTestMallProbe {

inline constexpr qint64 SAGE_TEST_CANCELED_PROBE_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 4;

inline SageMallProbeReport makeReport(SageMall mall)
{
    return SageMallProbeReport(mall, QDateTime(QDate(2026, 11, 11), QTime(9, 0)), QStringLiteral("0.1.0"));
}

}
