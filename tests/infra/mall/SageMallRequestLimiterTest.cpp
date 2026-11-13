#include "infra/mall/SageMallRequestLimiter.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"

#include <QDeadlineTimer>
#include <QElapsedTimer>
#include <QList>
#include <QMap>
#include <QMutex>
#include <QMutexLocker>
#include <QSemaphore>
#include <QString>
#include <QTest>
#include <QThreadPool>

#include <algorithm>
#include <functional>

namespace {

constexpr int SAGE_TEST_INTERVAL_MS = 200;
constexpr int SAGE_TEST_LONG_INTERVAL_MS = 2000;
constexpr int SAGE_TEST_THREAD_COUNT = 4;
constexpr int SAGE_TEST_CANCEL_AFTER_MS = SAGE_MALL_CANCEL_POLL_MS * 2;
constexpr qint64 SAGE_TEST_CANCELED_WAIT_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 6;
constexpr qint64 SAGE_TEST_NO_WAIT_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 4;
constexpr int SAGE_TEST_HOLD_MS = 500;
constexpr int SAGE_TEST_SHORT_HOLD_MS = 200;
constexpr int SAGE_TEST_CANCEL_AFTER_SHORT_HOLD_MS = SAGE_TEST_SHORT_HOLD_MS * 3;
constexpr int SAGE_TEST_OVER_LIMIT_HOLD_MS = SAGE_MALL_RETRY_WAIT_MAX_MS + 1000;
constexpr int SAGE_TEST_WAITING_TURN_INTERVAL_MS = 1000;
constexpr int SAGE_TEST_HOLD_DURING_WAIT_MS = 1500;
constexpr int SAGE_TEST_CANCEL_CHECKS_BEFORE_WAIT = 2;
constexpr int SAGE_TEST_WAIT_STARTED_LIMIT_MS = 5000;
constexpr int SAGE_TEST_HOLD_PLACED_LIMIT_MS = 5000;
constexpr int SAGE_TEST_GATE_PERMIT_COUNT = 1;
constexpr int SAGE_TEST_TURN_DONE_LIMIT_MS = 10000;
constexpr int SAGE_TEST_OVER_LIMIT_HOLD_DURING_WAIT_MS = SAGE_MALL_RETRY_WAIT_MAX_MS + SAGE_TEST_TURN_DONE_LIMIT_MS;
constexpr int SAGE_TEST_COUPANG_ALLOWED_ERRORS = 20;
constexpr int SAGE_TEST_COUPANG_ERROR_WINDOW_MS = 5000;
constexpr int SAGE_TEST_COUPANG_ERROR_HOLD_MS = 600000;
constexpr qint64 SAGE_TEST_ERROR_HOLD_REMAINING_MARGIN_MS = 10000;
constexpr int SAGE_TEST_SHORT_ERROR_WINDOW_MS = 300;
constexpr int SAGE_TEST_AFTER_SHORT_ERROR_WINDOW_MS = SAGE_TEST_SHORT_ERROR_WINDOW_MS * 2;
const QMap<SageMall, int> SAGE_TEST_NO_INTERVALS{};
const QMap<SageMall, SageMallErrorHoldRule> SAGE_TEST_NO_ERROR_HOLD_RULES{};

bool neverCanceled()
{
    return false;
}

SageMallTurnResult turnOf(SageMallRequestLimiter& limiter, SageMall mall, const std::function<bool()>& isCanceled)
{
    qint64 holdRemainingMs = 0;
    return limiter.waitForTurn(mall, isCanceled, holdRemainingMs);
}

struct SageTestWaitingTurn
{
    QSemaphore m_turnReserved{};
    QSemaphore m_holdPlaced{};
    int m_cancelCheckCount = 0;
    SageMallTurnResult m_result = SageMallTurnResult::Canceled;
    qint64 m_holdRemainingMs = 0;
    qint64 m_doneElapsedMs = 0;
};

void startWaitingTurn(QThreadPool& pool, SageMallRequestLimiter& limiter, SageMall mall, const QElapsedTimer& elapsed,
                      SageTestWaitingTurn& waitingTurn)
{
    pool.start([&limiter, mall, &elapsed, &waitingTurn]() {
        waitingTurn.m_result = limiter.waitForTurn(
            mall,
            [&waitingTurn]() {
                ++waitingTurn.m_cancelCheckCount;
                if (waitingTurn.m_cancelCheckCount != SAGE_TEST_CANCEL_CHECKS_BEFORE_WAIT) {
                    return false;
                }
                waitingTurn.m_turnReserved.release();
                return !waitingTurn.m_holdPlaced.tryAcquire(SAGE_TEST_GATE_PERMIT_COUNT,
                                                            SAGE_TEST_HOLD_PLACED_LIMIT_MS);
            },
            waitingTurn.m_holdRemainingMs);
        waitingTurn.m_doneElapsedMs = elapsed.elapsed();
    });
}

void recordErrors(SageMallRequestLimiter& limiter, SageMall mall, int errorCount)
{
    for (int errorIndex = 0; errorIndex < errorCount; ++errorIndex) {
        limiter.recordError(mall);
    }
}

bool waitUntilTurnIsReserved(SageTestWaitingTurn& waitingTurn)
{
    return waitingTurn.m_turnReserved.tryAcquire(SAGE_TEST_GATE_PERMIT_COUNT, SAGE_TEST_WAIT_STARTED_LIMIT_MS);
}

}

class SageMallRequestLimiterTest : public QObject
{
    Q_OBJECT

private slots:
    void firstTurnOfMallDoesNotWait();
    void nextTurnOfSameMallWaitsInterval();
    void otherMallDoesNotWaitForBusyMall();
    void concurrentTurnsOfSameMallAreSpacedByInterval();
    void waitForTurnEndsSoonAfterCancel();
    void alreadyCanceledTurnDoesNotWait();
    void heldTurnComesAfterHoldTime();
    void earlierHoldDoesNotBringTurnForward();
    void turnHeldOverLimitEndsAtOnceWithRemainingHold();
    void otherMallDoesNotWaitForMallHeldOverLimit();
    void reservedTurnComesAfterHoldPlacedWhileWaiting();
    void reservedTurnEndsHeldWhenHoldOverLimitIsPlacedWhileWaiting();
    void errorHoldRuleIsOnlyCoupangTwentyErrorsInFiveSecondsForTenMinutes();
    void twentyErrorsWithinWindowDoNotHoldCoupang();
    void twentyFirstErrorWithinWindowHoldsCoupangForTenMinutes();
    void errorsOlderThanWindowAreNotCounted();
    void errorsOfMallWithoutRuleDoNotHold();
};

void SageMallRequestLimiterTest::firstTurnOfMallDoesNotWait()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}}, SAGE_TEST_NO_ERROR_HOLD_RULES);
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::nextTurnOfSameMallWaitsInterval()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_INTERVAL_MS}}, SAGE_TEST_NO_ERROR_HOLD_RULES);
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);
    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() >= SAGE_TEST_INTERVAL_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::otherMallDoesNotWaitForBusyMall()
{
    SageMallRequestLimiter limiter(
        {{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}, {SageMall::Coupang, SAGE_TEST_LONG_INTERVAL_MS}},
        SAGE_TEST_NO_ERROR_HOLD_RULES);
    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Coupang, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::concurrentTurnsOfSameMallAreSpacedByInterval()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_INTERVAL_MS}}, SAGE_TEST_NO_ERROR_HOLD_RULES);
    QMutex turnTimesMutex;
    QList<qint64> turnTimesMs;
    QElapsedTimer elapsed;
    elapsed.start();
    QThreadPool pool;
    pool.setMaxThreadCount(SAGE_TEST_THREAD_COUNT);

    for (int threadIndex = 0; threadIndex < SAGE_TEST_THREAD_COUNT; ++threadIndex) {
        pool.start([&limiter, &turnTimesMutex, &turnTimesMs, &elapsed]() {
            const bool isTurn = turnOf(limiter, SageMall::Naver, neverCanceled) == SageMallTurnResult::Ready;
            const QMutexLocker locker(&turnTimesMutex);
            turnTimesMs.append(isTurn ? elapsed.elapsed() : -1);
        });
    }
    pool.waitForDone();

    QCOMPARE(turnTimesMs.size(), SAGE_TEST_THREAD_COUNT);
    std::sort(turnTimesMs.begin(), turnTimesMs.end());
    for (int turnIndex = 0; turnIndex < SAGE_TEST_THREAD_COUNT; ++turnIndex) {
        QVERIFY2(turnTimesMs.at(turnIndex) >= turnIndex * SAGE_TEST_INTERVAL_MS,
                 qPrintable(QStringLiteral("%1: %2").arg(turnIndex).arg(turnTimesMs.at(turnIndex))));
    }
}

void SageMallRequestLimiterTest::waitForTurnEndsSoonAfterCancel()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}}, SAGE_TEST_NO_ERROR_HOLD_RULES);
    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);
    const QDeadlineTimer cancelDeadline(SAGE_TEST_CANCEL_AFTER_MS);
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallTurnResult turn =
        turnOf(limiter, SageMall::Naver, [&cancelDeadline]() { return cancelDeadline.hasExpired(); });

    const qint64 elapsedMs = elapsed.elapsed();
    QCOMPARE(turn, SageMallTurnResult::Canceled);
    QVERIFY2(elapsedMs < SAGE_TEST_CANCELED_WAIT_LIMIT_MS, qPrintable(QString::number(elapsedMs)));
}

void SageMallRequestLimiterTest::alreadyCanceledTurnDoesNotWait()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}}, SAGE_TEST_NO_ERROR_HOLD_RULES);
    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Naver, []() { return true; }), SageMallTurnResult::Canceled);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::heldTurnComesAfterHoldTime()
{
    SageMallRequestLimiter limiter({{SageMall::Cafe24, SAGE_TEST_INTERVAL_MS}}, SAGE_TEST_NO_ERROR_HOLD_RULES);
    QElapsedTimer elapsed;
    elapsed.start();
    limiter.holdTurnsUntil(SageMall::Cafe24, QDeadlineTimer(SAGE_TEST_HOLD_MS, Qt::PreciseTimer));

    QCOMPARE(turnOf(limiter, SageMall::Cafe24, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() >= SAGE_TEST_HOLD_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::earlierHoldDoesNotBringTurnForward()
{
    SageMallRequestLimiter limiter({{SageMall::Cafe24, SAGE_TEST_LONG_INTERVAL_MS}}, SAGE_TEST_NO_ERROR_HOLD_RULES);
    QCOMPARE(turnOf(limiter, SageMall::Cafe24, neverCanceled), SageMallTurnResult::Ready);
    limiter.holdTurnsUntil(SageMall::Cafe24, QDeadlineTimer(SAGE_TEST_SHORT_HOLD_MS, Qt::PreciseTimer));
    const QDeadlineTimer cancelDeadline(SAGE_TEST_CANCEL_AFTER_SHORT_HOLD_MS);

    const SageMallTurnResult turn =
        turnOf(limiter, SageMall::Cafe24, [&cancelDeadline]() { return cancelDeadline.hasExpired(); });

    QCOMPARE(turn, SageMallTurnResult::Canceled);
}

void SageMallRequestLimiterTest::turnHeldOverLimitEndsAtOnceWithRemainingHold()
{
    SageMallRequestLimiter limiter({{SageMall::Cafe24, SAGE_TEST_INTERVAL_MS}}, SAGE_TEST_NO_ERROR_HOLD_RULES);
    limiter.holdTurnsUntil(SageMall::Cafe24, QDeadlineTimer(SAGE_TEST_OVER_LIMIT_HOLD_MS, Qt::PreciseTimer));
    qint64 holdRemainingMs = 0;
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallTurnResult turn = limiter.waitForTurn(SageMall::Cafe24, neverCanceled, holdRemainingMs);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
    QCOMPARE(turn, SageMallTurnResult::Held);
    QVERIFY2(holdRemainingMs > SAGE_MALL_RETRY_WAIT_MAX_MS, qPrintable(QString::number(holdRemainingMs)));
    QVERIFY2(holdRemainingMs <= SAGE_TEST_OVER_LIMIT_HOLD_MS, qPrintable(QString::number(holdRemainingMs)));
}

void SageMallRequestLimiterTest::otherMallDoesNotWaitForMallHeldOverLimit()
{
    SageMallRequestLimiter limiter(
        {{SageMall::Cafe24, SAGE_TEST_INTERVAL_MS}, {SageMall::Coupang, SAGE_TEST_INTERVAL_MS}},
        SAGE_TEST_NO_ERROR_HOLD_RULES);
    limiter.holdTurnsUntil(SageMall::Cafe24, QDeadlineTimer(SAGE_TEST_OVER_LIMIT_HOLD_MS, Qt::PreciseTimer));
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Coupang, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::reservedTurnComesAfterHoldPlacedWhileWaiting()
{
    static_assert(SAGE_TEST_WAITING_TURN_INTERVAL_MS < SAGE_TEST_HOLD_DURING_WAIT_MS);
    SageMallRequestLimiter limiter({{SageMall::Coupang, SAGE_TEST_WAITING_TURN_INTERVAL_MS}},
                                   SAGE_TEST_NO_ERROR_HOLD_RULES);
    QCOMPARE(turnOf(limiter, SageMall::Coupang, neverCanceled), SageMallTurnResult::Ready);
    QElapsedTimer elapsed;
    elapsed.start();
    SageTestWaitingTurn waitingTurn;
    QThreadPool pool;
    startWaitingTurn(pool, limiter, SageMall::Coupang, elapsed, waitingTurn);
    QVERIFY(waitUntilTurnIsReserved(waitingTurn));

    const qint64 holdStartMs = elapsed.elapsed();
    limiter.holdTurnsUntil(SageMall::Coupang, QDeadlineTimer(SAGE_TEST_HOLD_DURING_WAIT_MS, Qt::PreciseTimer));
    waitingTurn.m_holdPlaced.release();
    QVERIFY(pool.waitForDone(SAGE_TEST_TURN_DONE_LIMIT_MS));

    QCOMPARE(waitingTurn.m_result, SageMallTurnResult::Ready);
    QVERIFY2(waitingTurn.m_doneElapsedMs >= holdStartMs + SAGE_TEST_HOLD_DURING_WAIT_MS,
             qPrintable(QStringLiteral("%1 %2").arg(holdStartMs).arg(waitingTurn.m_doneElapsedMs)));
}

void SageMallRequestLimiterTest::reservedTurnEndsHeldWhenHoldOverLimitIsPlacedWhileWaiting()
{
    static_assert(SAGE_TEST_WAITING_TURN_INTERVAL_MS < SAGE_TEST_TURN_DONE_LIMIT_MS);
    SageMallRequestLimiter limiter({{SageMall::Coupang, SAGE_TEST_WAITING_TURN_INTERVAL_MS}},
                                   SAGE_TEST_NO_ERROR_HOLD_RULES);
    QCOMPARE(turnOf(limiter, SageMall::Coupang, neverCanceled), SageMallTurnResult::Ready);
    QElapsedTimer elapsed;
    elapsed.start();
    SageTestWaitingTurn waitingTurn;
    QThreadPool pool;
    startWaitingTurn(pool, limiter, SageMall::Coupang, elapsed, waitingTurn);
    QVERIFY(waitUntilTurnIsReserved(waitingTurn));

    limiter.holdTurnsUntil(SageMall::Coupang,
                           QDeadlineTimer(SAGE_TEST_OVER_LIMIT_HOLD_DURING_WAIT_MS, Qt::PreciseTimer));
    waitingTurn.m_holdPlaced.release();
    QVERIFY(pool.waitForDone(SAGE_TEST_TURN_DONE_LIMIT_MS));

    QCOMPARE(waitingTurn.m_result, SageMallTurnResult::Held);
    QVERIFY2(waitingTurn.m_doneElapsedMs >= SAGE_TEST_WAITING_TURN_INTERVAL_MS - SAGE_MALL_CANCEL_POLL_MS,
             qPrintable(QString::number(waitingTurn.m_doneElapsedMs)));
    QVERIFY2(waitingTurn.m_holdRemainingMs > SAGE_MALL_RETRY_WAIT_MAX_MS,
             qPrintable(QString::number(waitingTurn.m_holdRemainingMs)));
}

void SageMallRequestLimiterTest::errorHoldRuleIsOnlyCoupangTwentyErrorsInFiveSecondsForTenMinutes()
{
    QCOMPARE(SAGE_MALL_ERROR_HOLD_RULES.size(), 1);
    QVERIFY(SAGE_MALL_ERROR_HOLD_RULES.contains(SageMall::Coupang));
    const SageMallErrorHoldRule rule = SAGE_MALL_ERROR_HOLD_RULES.value(SageMall::Coupang);
    QCOMPARE(rule.m_allowedErrorCount, SAGE_TEST_COUPANG_ALLOWED_ERRORS);
    QCOMPARE(rule.m_windowMs, SAGE_TEST_COUPANG_ERROR_WINDOW_MS);
    QCOMPARE(rule.m_holdMs, SAGE_TEST_COUPANG_ERROR_HOLD_MS);
}

void SageMallRequestLimiterTest::twentyErrorsWithinWindowDoNotHoldCoupang()
{
    SageMallRequestLimiter limiter(SAGE_TEST_NO_INTERVALS, SAGE_MALL_ERROR_HOLD_RULES);
    recordErrors(limiter, SageMall::Coupang, SAGE_TEST_COUPANG_ALLOWED_ERRORS);
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Coupang, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::twentyFirstErrorWithinWindowHoldsCoupangForTenMinutes()
{
    SageMallRequestLimiter limiter(SAGE_TEST_NO_INTERVALS, SAGE_MALL_ERROR_HOLD_RULES);
    recordErrors(limiter, SageMall::Coupang, SAGE_TEST_COUPANG_ALLOWED_ERRORS + 1);
    qint64 holdRemainingMs = 0;
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallTurnResult turn = limiter.waitForTurn(SageMall::Coupang, neverCanceled, holdRemainingMs);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
    QCOMPARE(turn, SageMallTurnResult::Held);
    QVERIFY2(holdRemainingMs > SAGE_TEST_COUPANG_ERROR_HOLD_MS - SAGE_TEST_ERROR_HOLD_REMAINING_MARGIN_MS,
             qPrintable(QString::number(holdRemainingMs)));
    QVERIFY2(holdRemainingMs <= SAGE_TEST_COUPANG_ERROR_HOLD_MS, qPrintable(QString::number(holdRemainingMs)));
}

void SageMallRequestLimiterTest::errorsOlderThanWindowAreNotCounted()
{
    static_assert(SAGE_TEST_SHORT_ERROR_WINDOW_MS < SAGE_TEST_AFTER_SHORT_ERROR_WINDOW_MS);
    SageMallRequestLimiter limiter(
        SAGE_TEST_NO_INTERVALS,
        {{SageMall::Coupang,
          {SAGE_TEST_COUPANG_ALLOWED_ERRORS, SAGE_TEST_SHORT_ERROR_WINDOW_MS, SAGE_TEST_COUPANG_ERROR_HOLD_MS}}});
    recordErrors(limiter, SageMall::Coupang, SAGE_TEST_COUPANG_ALLOWED_ERRORS);
    QTest::qSleep(SAGE_TEST_AFTER_SHORT_ERROR_WINDOW_MS);
    limiter.recordError(SageMall::Coupang);

    QCOMPARE(turnOf(limiter, SageMall::Coupang, neverCanceled), SageMallTurnResult::Ready);

    recordErrors(limiter, SageMall::Coupang, SAGE_TEST_COUPANG_ALLOWED_ERRORS);
    QCOMPARE(turnOf(limiter, SageMall::Coupang, neverCanceled), SageMallTurnResult::Held);
}

void SageMallRequestLimiterTest::errorsOfMallWithoutRuleDoNotHold()
{
    SageMallRequestLimiter limiter(SAGE_TEST_NO_INTERVALS, SAGE_MALL_ERROR_HOLD_RULES);
    recordErrors(limiter, SageMall::Naver, SAGE_TEST_COUPANG_ALLOWED_ERRORS + 1);
    recordErrors(limiter, SageMall::Cafe24, SAGE_TEST_COUPANG_ALLOWED_ERRORS + 1);
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);
    QCOMPARE(turnOf(limiter, SageMall::Cafe24, neverCanceled), SageMallTurnResult::Ready);
    QCOMPARE(turnOf(limiter, SageMall::Coupang, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

QTEST_GUILESS_MAIN(SageMallRequestLimiterTest)
#include "SageMallRequestLimiterTest.moc"
