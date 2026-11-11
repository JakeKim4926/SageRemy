#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QDeadlineTimer>
#include <QMap>
#include <QMutex>

#include <functional>

class SageMallRequestLimiter
{
public:
    explicit SageMallRequestLimiter(const QMap<SageMall, int>& intervalsMs);

    bool waitForTurn(SageMall mall, const std::function<bool()>& isCanceled);

private:
    QDeadlineTimer reserveTurn(SageMall mall);

private:
    QMap<SageMall, int> m_intervalsMs{};
    QMap<SageMall, QDeadlineTimer> m_nextTurns{};
    QMutex m_mutex{};
};
