#include "infra/mall/SageMallRequestLimiter.h"

#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"

#include <QDeadlineTimer>
#include <QMutexLocker>

#include <algorithm>
#include <functional>
#include <optional>

SageMallRequestLimiter::SageMallRequestLimiter(const QMap<SageMall, int>& intervalsMs)
    : m_intervalsMs(intervalsMs)
{
}

SageMallTurnResult SageMallRequestLimiter::waitForTurn(SageMall mall, const std::function<bool()>& isCanceled,
                                                       qint64& outHoldRemainingMs)
{
    if (isCanceled()) {
        return SageMallTurnResult::Canceled;
    }
    const std::optional<QDeadlineTimer> turn = reserveTurn(mall, outHoldRemainingMs);
    if (!turn.has_value()) {
        return SageMallTurnResult::Held;
    }
    return SageMallHttp::waitForDeadline(turn.value(), isCanceled) ? SageMallTurnResult::Ready
                                                                   : SageMallTurnResult::Canceled;
}

void SageMallRequestLimiter::holdTurnsUntil(SageMall mall, const QDeadlineTimer& resumeTime)
{
    const QMutexLocker locker(&m_mutex);
    const QDeadlineTimer now = QDeadlineTimer::current(Qt::PreciseTimer);
    m_nextTurns.insert(mall, std::max(m_nextTurns.value(mall, now), resumeTime));
    m_holdEnds.insert(mall, std::max(m_holdEnds.value(mall, now), resumeTime));
}

std::optional<QDeadlineTimer> SageMallRequestLimiter::reserveTurn(SageMall mall, qint64& outHoldRemainingMs)
{
    const QMutexLocker locker(&m_mutex);
    const QDeadlineTimer now = QDeadlineTimer::current(Qt::PreciseTimer);
    const qint64 holdRemainingMs = m_holdEnds.value(mall, now).remainingTime();
    if (holdRemainingMs > SAGE_MALL_RETRY_WAIT_MAX_MS) {
        outHoldRemainingMs = holdRemainingMs;
        return std::nullopt;
    }
    const QDeadlineTimer turn = std::max(now, m_nextTurns.value(mall, now));
    m_nextTurns.insert(mall, turn + m_intervalsMs.value(mall, SAGE_MALL_REQUEST_INTERVAL_NONE_MS));
    return turn;
}
