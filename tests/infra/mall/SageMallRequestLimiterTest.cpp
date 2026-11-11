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

namespace {

constexpr int SAGE_TEST_INTERVAL_MS = 200;
constexpr int SAGE_TEST_LONG_INTERVAL_MS = 2000;
constexpr int SAGE_TEST_THREAD_COUNT = 4;
constexpr int SAGE_TEST_CANCEL_AFTER_MS = SAGE_MALL_CANCEL_POLL_MS * 2;
constexpr qint64 SAGE_TEST_CANCELED_WAIT_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 6;
constexpr qint64 SAGE_TEST_NO_WAIT_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 4;

bool neverCanceled()
{
    return false;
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
};

void SageMallRequestLimiterTest::firstTurnOfMallDoesNotWait()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}});
    QElapsedTimer elapsed;
    elapsed.start();

    QVERIFY(limiter.waitForTurn(SageMall::Naver, neverCanceled));

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::nextTurnOfSameMallWaitsInterval()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_INTERVAL_MS}});
    QElapsedTimer elapsed;
    elapsed.start();

    QVERIFY(limiter.waitForTurn(SageMall::Naver, neverCanceled));
    QVERIFY(limiter.waitForTurn(SageMall::Naver, neverCanceled));

    QVERIFY2(elapsed.elapsed() >= SAGE_TEST_INTERVAL_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallRequestLimiterTest::otherMallDoesNotWaitForBusyMall()
{
    SageMallRequestLimiter limiter(
        {{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}, {SageMall::Coupang, SAGE_TEST_LONG_INTERVAL_MS}});
    QVERIFY(limiter.waitForTurn(SageMall::Naver, neverCanceled));
    QElapsedTimer elapsed;
    elapsed.start();

    QVERIFY(limiter.waitForTurn(SageMall::Coupang, neverCanceled));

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
            const bool isTurn = limiter.waitForTurn(SageMall::Naver, neverCanceled);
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
    QVERIFY(limiter.waitForTurn(SageMall::Naver, neverCanceled));
    const QDeadlineTimer cancelDeadline(SAGE_TEST_CANCEL_AFTER_MS);
    QElapsedTimer elapsed;
    elapsed.start();

    const bool isTurn =
        limiter.waitForTurn(SageMall::Naver, [&cancelDeadline]() { return cancelDeadline.hasExpired(); });

    const qint64 elapsedMs = elapsed.elapsed();
    QVERIFY(!isTurn);
    QVERIFY2(elapsedMs < SAGE_TEST_CANCELED_WAIT_LIMIT_MS, qPrintable(QString::number(elapsedMs)));
}

void SageMallRequestLimiterTest::alreadyCanceledTurnDoesNotWait()
{
    SageMallRequestLimiter limiter({{SageMall::Naver, SAGE_TEST_LONG_INTERVAL_MS}});
    QVERIFY(limiter.waitForTurn(SageMall::Naver, neverCanceled));
    QElapsedTimer elapsed;
    elapsed.start();

    QVERIFY(!limiter.waitForTurn(SageMall::Naver, []() { return true; }));

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_NO_WAIT_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
}

QTEST_GUILESS_MAIN(SageMallRequestLimiterTest)
#include "SageMallRequestLimiterTest.moc"
