#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"

#include <QDeadlineTimer>
#include <QList>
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
    SageMallRequestLimiter(const QMap<SageMall, int>& intervalsMs,
                           const QMap<SageMall, SageMallErrorHoldRule>& errorHoldRules);

    SageMallTurnResult waitForTurn(SageMall mall, const std::function<bool()>& isCanceled, qint64& outHoldRemainingMs);
    void holdTurnsUntil(SageMall mall, const QDeadlineTimer& resumeTime);
    void recordError(SageMall mall);

private:
    std::optional<QDeadlineTimer> reserveTurn(SageMall mall, qint64& outHoldRemainingMs);
    bool isHeld(SageMall mall) const;
    void delayTurnsUntil(SageMall mall, const QDeadlineTimer& resumeTime);

private:
    QMap<SageMall, int> m_intervalsMs{};
    QMap<SageMall, SageMallErrorHoldRule> m_errorHoldRules{};
    QMap<SageMall, QDeadlineTimer> m_nextTurns{};
    QMap<SageMall, QDeadlineTimer> m_holdEnds{};
    QMap<SageMall, QList<QDeadlineTimer>> m_errorWindowEnds{};
    mutable QMutex m_mutex{};
};
