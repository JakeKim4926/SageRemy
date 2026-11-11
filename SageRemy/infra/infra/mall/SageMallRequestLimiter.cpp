#include "infra/mall/SageMallRequestLimiter.h"

#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"

#include <QDeadlineTimer>
#include <QMutexLocker>

#include <algorithm>
#include <functional>

SageMallRequestLimiter::SageMallRequestLimiter(const QMap<SageMall, int>& intervalsMs)
    : m_intervalsMs(intervalsMs)
{
}

bool SageMallRequestLimiter::waitForTurn(SageMall mall, const std::function<bool()>& isCanceled)
{
    if (isCanceled()) {
        return false;
    }
    return SageMallHttp::waitForDeadline(reserveTurn(mall), isCanceled);
}

QDeadlineTimer SageMallRequestLimiter::reserveTurn(SageMall mall)
{
    const QMutexLocker locker(&m_mutex);
    const QDeadlineTimer now = QDeadlineTimer::current(Qt::PreciseTimer);
    const QDeadlineTimer turn = std::max(now, m_nextTurns.value(mall, now));
    m_nextTurns.insert(mall, turn + m_intervalsMs.value(mall, SAGE_MALL_REQUEST_INTERVAL_NONE_MS));
    return turn;
}
