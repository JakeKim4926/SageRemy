#include "infra/mall/SageMallRequestLimiter.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"

#include <QDeadlineTimer>
#include <QElapsedTimer>
#include <QList>
#include <QMap>
#include <QMutex>
#include <QMutexLocker>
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

bool neverCanceled()
{
    return false;
}

SageMallTurnResult turnOf(SageMallRequestLimiter& limiter, SageMall mall, const std::function<bool()>& isCanceled)
{
    qint64 holdRemainingMs = 0;
    return limiter.waitForTurn(mall, isCanceled, holdRemainingMs);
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
};

void SageMallRequestLimiterTest::firstTurnOfMallDoesNotWait()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}});
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::nextTurnOfSameMallWaitsInterval()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_INTERVAL_MS}});
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);
    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() >= SAGE_TEST_INTERVAL_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::otherMallDoesNotWaitForBusyMall()
{
    SageMallRequestLimiter limiter(
        {{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}, {SageMall::Coupang, SAGE_TEST_LONG_INTERVAL_MS}});
    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Coupang, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::concurrentTurnsOfSameMallAreSpacedByInterval()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_INTERVAL_MS}});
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
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}});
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
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}});
    QCOMPARE(turnOf(limiter, SageMall::Naver, neverCanceled), SageMallTurnResult::Ready);
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Naver, []() { return true; }), SageMallTurnResult::Canceled);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::heldTurnComesAfterHoldTime()
{
    SageMallRequestLimiter limiter({{SageMall::Cafe24, SAGE_TEST_INTERVAL_MS}});
    QElapsedTimer elapsed;
    elapsed.start();
    limiter.holdTurnsUntil(SageMall::Cafe24, QDeadlineTimer(SAGE_TEST_HOLD_MS, Qt::PreciseTimer));

    QCOMPARE(turnOf(limiter, SageMall::Cafe24, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() >= SAGE_TEST_HOLD_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::earlierHoldDoesNotBringTurnForward()
{
    SageMallRequestLimiter limiter({{SageMall::Cafe24, SAGE_TEST_LONG_INTERVAL_MS}});
    QCOMPARE(turnOf(limiter, SageMall::Cafe24, neverCanceled), SageMallTurnResult::Ready);
    limiter.holdTurnsUntil(SageMall::Cafe24, QDeadlineTimer(SAGE_TEST_SHORT_HOLD_MS, Qt::PreciseTimer));
    const QDeadlineTimer cancelDeadline(SAGE_TEST_CANCEL_AFTER_SHORT_HOLD_MS);

    const SageMallTurnResult turn =
        turnOf(limiter, SageMall::Cafe24, [&cancelDeadline]() { return cancelDeadline.hasExpired(); });

    QCOMPARE(turn, SageMallTurnResult::Canceled);
}

void SageMallRequestLimiterTest::turnHeldOverLimitEndsAtOnceWithRemainingHold()
{
    SageMallRequestLimiter limiter({{SageMall::Cafe24, SAGE_TEST_INTERVAL_MS}});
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
        {{SageMall::Cafe24, SAGE_TEST_INTERVAL_MS}, {SageMall::Coupang, SAGE_TEST_INTERVAL_MS}});
    limiter.holdTurnsUntil(SageMall::Cafe24, QDeadlineTimer(SAGE_TEST_OVER_LIMIT_HOLD_MS, Qt::PreciseTimer));
    QElapsedTimer elapsed;
    elapsed.start();

    QCOMPARE(turnOf(limiter, SageMall::Coupang, neverCanceled), SageMallTurnResult::Ready);

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

QTEST_GUILESS_MAIN(SageMallRequestLimiterTest)
#include "SageMallRequestLimiterTest.moc"
