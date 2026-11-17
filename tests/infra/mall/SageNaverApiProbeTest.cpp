#include "infra/mall/SageNaverApiProbe.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QElapsedTimer>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>

namespace {

constexpr int SAGE_TEST_CANCEL_AFTER_MS = SAGE_MALL_CANCEL_POLL_MS * 2;
constexpr qint64 SAGE_TEST_CANCELED_PROBE_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 4;

SageMallProbeReport makeReport(SageMall mall)
{
    return SageMallProbeReport(mall, QDateTime(QDate(2026, 11, 11), QTime(9, 0)), QStringLiteral("0.1.0"));
}

}

class SageNaverApiProbeTest : public QObject
{
    Q_OBJECT

private slots:
    void ordersQueryCoversOnePaymentDayWithinTwentyFourHours();
    void readPageCountsContentsAndReadsHasNext();
    void readPageListsProductOrderFieldNamesOnly();
    void readPageOfErrorBodyIsEmpty();
    void runSkipsRemainingStepsWhenCanceled();
    void runEndsSoonWhenCanceledDuringRequestInterval();

private:
    static QByteArray conditionalProductOrdersShapedLikeCommerceApiDocs();
};

QByteArray SageNaverApiProbeTest::conditionalProductOrdersShapedLikeCommerceApiDocs()
{
    return QByteArray(R"({
        "timestamp": "2024-11-05T10:00:00.000+09:00",
        "traceId": "trace-1",
        "data": {
            "contents": [{
                "productOrderId": "2024110512345678",
                "content": {
                    "order": {
                        "orderId": "2024110500000001",
                        "paymentDate": "2024-11-04T13:20:11.0+09:00",
                        "ordererName": "홍길동",
                        "generalPaymentAmount": 25000
                    },
                    "productOrder": {
                        "productOrderStatus": "PAYED",
                        "initialPaymentAmount": 25000,
                        "remainPaymentAmount": 25000,
                        "deliveryFeeAmount": 3000
                    }
                }
            }],
            "pagination": {"page": 1, "size": 1, "hasNext": true}
        }
    })");
}

void SageNaverApiProbeTest::ordersQueryCoversOnePaymentDayWithinTwentyFourHours()
{
    QCOMPARE(SageNaverApiProbe::ordersQuery(QDate(2024, 11, 4), 300),
             QStringLiteral("from=2024-11-04T00%3A00%3A00.000%2B09%3A00&to=2024-11-04T23%3A59%3A59.999%2B09%3A00"
                            "&rangeType=PAYED_DATETIME&pageSize=300"));
}

void SageNaverApiProbeTest::readPageCountsContentsAndReadsHasNext()
{
    const SageNaverProbePage page = SageNaverApiProbe::readPage(conditionalProductOrdersShapedLikeCommerceApiDocs());

    QCOMPARE(page.m_count, 1);
    QVERIFY(page.m_hasNext);
}

void SageNaverApiProbeTest::readPageListsProductOrderFieldNamesOnly()
{
    const SageNaverProbePage page = SageNaverApiProbe::readPage(conditionalProductOrdersShapedLikeCommerceApiDocs());

    const QStringList paths = SageMallProbeReport::fieldPaths(page.m_firstProductOrder);

    QCOMPARE(
        paths,
        QStringList({QStringLiteral("content.order.generalPaymentAmount"), QStringLiteral("content.order.orderId"),
                     QStringLiteral("content.order.ordererName"), QStringLiteral("content.order.paymentDate"),
                     QStringLiteral("content.productOrder.deliveryFeeAmount"),
                     QStringLiteral("content.productOrder.initialPaymentAmount"),
                     QStringLiteral("content.productOrder.productOrderStatus"),
                     QStringLiteral("content.productOrder.remainPaymentAmount"), QStringLiteral("productOrderId")}));
    const QString joined = paths.join(QStringLiteral(", "));
    QVERIFY(!joined.contains(QStringLiteral("홍길동")));
    QVERIFY(!joined.contains(QStringLiteral("25000")));
    QVERIFY(!joined.contains(QStringLiteral("2024110512345678")));
}

void SageNaverApiProbeTest::readPageOfErrorBodyIsEmpty()
{
    const SageNaverProbePage page =
        SageNaverApiProbe::readPage(QByteArray(R"({"code":"104105","message":"조회 기간 초과"})"));

    QCOMPARE(page.m_count, 0);
    QVERIFY(!page.m_hasNext);
    QVERIFY(!page.m_firstProductOrder.isObject());
}

void SageNaverApiProbeTest::runSkipsRemainingStepsWhenCanceled()
{
    SageMallProbeReport report = makeReport(SageMall::Naver);
    const qsizetype headerLineCount = report.lines().size();
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    QElapsedTimer elapsed;
    elapsed.start();

    const bool isCompleted = SageNaverApiProbe::run(
        SAGE_NAVER_API_HOST, QStringLiteral("token-1"), QByteArray(R"({"expires_in":10800})"), QDate(2026, 11, 11),
        limiter, []() { return true; }, report);

    QVERIFY(!isCompleted);
    QVERIFY(elapsed.elapsed() < SAGE_TEST_CANCELED_PROBE_LIMIT_MS);
    QCOMPARE(report.lines().size(), headerLineCount + 1);
}

void SageNaverApiProbeTest::runEndsSoonWhenCanceledDuringRequestInterval()
{
    static_assert(SAGE_TEST_CANCEL_AFTER_MS + SAGE_TEST_CANCELED_PROBE_LIMIT_MS < SAGE_NAVER_REQUEST_INTERVAL_MS);
    SageMallProbeReport report = makeReport(SageMall::Naver);
    const qsizetype headerLineCount = report.lines().size();
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    qint64 holdRemainingMs = 0;
    QCOMPARE(limiter.waitForTurn(SageMall::Naver, []() { return false; }, holdRemainingMs), SageMallTurnResult::Ready);
    const QDeadlineTimer cancelDeadline(SAGE_TEST_CANCEL_AFTER_MS);
    QElapsedTimer elapsed;
    elapsed.start();

    const bool isCompleted = SageNaverApiProbe::run(
        SAGE_NAVER_API_HOST, QStringLiteral("token-1"), QByteArray(R"({"expires_in":10800})"), QDate(2026, 11, 11),
        limiter, [&cancelDeadline]() { return cancelDeadline.hasExpired(); }, report);

    const qint64 elapsedMs = elapsed.elapsed();
    QVERIFY(!isCompleted);
    QVERIFY2(elapsedMs < SAGE_TEST_CANCEL_AFTER_MS + SAGE_TEST_CANCELED_PROBE_LIMIT_MS,
             qPrintable(QString::number(elapsedMs)));
    QCOMPARE(report.lines().size(), headerLineCount + 1);
}

QTEST_APPLESS_MAIN(SageNaverApiProbeTest)
#include "SageNaverApiProbeTest.moc"
