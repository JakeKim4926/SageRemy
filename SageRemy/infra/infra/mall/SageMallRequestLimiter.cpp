#include "infra/mall/SageMallRequestLimiter.h"

#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"

#include <QDeadlineTimer>
#include <QList>
#include <QMap>
#include <QMutexLocker>

#include <algorithm>
#include <functional>
#include <optional>

SageMallRequestLimiter::SageMallRequestLimiter(const QMap<SageMall, int>& intervalsMs,
                                               const QMap<SageMall, SageMallErrorHoldRule>& errorHoldRules)
    : m_intervalsMs(intervalsMs)
    , m_errorHoldRules(errorHoldRules)
{
}

SageMallTurnResult SageMallRequestLimiter::waitForTurn(SageMall mall, const std::function<bool()>& isCanceled,
                                                       qint64& outHoldRemainingMs)
{
    if (isCanceled()) {
        return SageMallTurnResult::Canceled;
    }
    std::optional<QDeadlineTimer> turn = reserveTurn(mall, outHoldRemainingMs);
    while (turn.has_value()) {
        if (!SageMallHttp::waitForDeadline(turn.value(), isCanceled)) {
            return SageMallTurnResult::Canceled;
        }
        if (!isHeld(mall)) {
            return SageMallTurnResult::Ready;
        }
        turn = reserveTurn(mall, outHoldRemainingMs);
    }
    return SageMallTurnResult::Held;
}

void SageMallRequestLimiter::holdTurnsUntil(SageMall mall, const QDeadlineTimer& resumeTime)
{
    const QMutexLocker locker(&m_mutex);
    delayTurnsUntil(mall, resumeTime);
}

void SageMallRequestLimiter::recordError(SageMall mall)
{
    const QMutexLocker locker(&m_mutex);
    if (!m_errorHoldRules.contains(mall)) {
        return;
    }
    const SageMallErrorHoldRule rule = m_errorHoldRules.value(mall);
    QList<QDeadlineTimer>& errorWindowEnds = m_errorWindowEnds[mall];
    errorWindowEnds.removeIf([](const QDeadlineTimer& errorWindowEnd) { return errorWindowEnd.hasExpired(); });
    errorWindowEnds.append(QDeadlineTimer(rule.m_windowMs, Qt::PreciseTimer));
    if (errorWindowEnds.size() > rule.m_allowedErrorCount) {
        delayTurnsUntil(mall, QDeadlineTimer(rule.m_holdMs, Qt::PreciseTimer));
    }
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

bool SageMallRequestLimiter::isHeld(SageMall mall) const
{
    const QMutexLocker locker(&m_mutex);
    return m_holdEnds.contains(mall) && !m_holdEnds.value(mall).hasExpired();
}

void SageMallRequestLimiter::delayTurnsUntil(SageMall mall, const QDeadlineTimer& resumeTime)
{
    const QDeadlineTimer now = QDeadlineTimer::current(Qt::PreciseTimer);
    m_nextTurns.insert(mall, std::max(m_nextTurns.value(mall, now), resumeTime));
    m_holdEnds.insert(mall, std::max(m_holdEnds.value(mall, now), resumeTime));
}
