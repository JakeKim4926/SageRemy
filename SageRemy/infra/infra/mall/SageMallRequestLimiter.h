#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QDeadlineTimer>
#include <QMap>
#include <QMutex>

#include <functional>
#include <optional>

enum class SageMallTurnResult
{
    Ready,
    Canceled,
    Held
};

class SageMallRequestLimiter
{
public:
    explicit SageMallRequestLimiter(const QMap<SageMall, int>& intervalsMs);

    SageMallTurnResult waitForTurn(SageMall mall, const std::function<bool()>& isCanceled, qint64& outHoldRemainingMs);
    void holdTurnsUntil(SageMall mall, const QDeadlineTimer& resumeTime);

private:
    std::optional<QDeadlineTimer> reserveTurn(SageMall mall, qint64& outHoldRemainingMs);

private:
    QMap<SageMall, int> m_intervalsMs{};
    QMap<SageMall, QDeadlineTimer> m_nextTurns{};
    QMap<SageMall, QDeadlineTimer> m_holdEnds{};
    QMutex m_mutex{};
};
