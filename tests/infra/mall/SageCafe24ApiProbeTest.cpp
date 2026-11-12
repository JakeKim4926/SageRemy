#include "infra/mall/SageCafe24ApiProbe.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QElapsedTimer>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>

#include <optional>

namespace {

constexpr qint64 SAGE_TEST_CANCELED_PROBE_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 4;

SageMallProbeReport makeReport(SageMall mall)
{
    return SageMallProbeReport(mall, QDateTime(QDate(2026, 11, 11), QTime(9, 0)), QStringLiteral("0.1.0"));
}

}

class SageCafe24ApiProbeTest : public QObject
{
    Q_OBJECT

private slots:
    void halfDayRangeIsKstMidnightToBeforeNoon();
    void ordersCountQueryEncodesOffsetTime();
    void ordersQueryAsksOneOrderWithItems();
    void orderCountReadsCountField();
    void firstOrderListsFieldNamesOnly();
    void countComparisonNeedsBothCounts();
    void countComparisonIsNotComparableWhenDayHasNoOrders();
    void runSkipsRemainingStepsWhenCanceled();

private:
    static QByteArray ordersShapedLikeApidocsGetOrders();
};

QByteArray SageCafe24ApiProbeTest::ordersShapedLikeApidocsGetOrders()
{
    return QByteArray(R"({
        "orders": [{
            "shop_no": 1,
            "order_id": "20241104-0000001",
            "order_date": "2024-11-04T10:00:00+09:00",
            "payment_date": "2024-11-04T10:01:00+09:00",
            "billing_name": "홍길동",
            "payment_amount": "12000.00",
            "initial_order_amount": {"order_price_amount": "12000.00", "shipping_fee": "2500.00"},
            "items": [{"item_no": 1, "product_name": "상품A", "product_price": "12000.00"}]
        }]
    })");
}

void SageCafe24ApiProbeTest::halfDayRangeIsKstMidnightToBeforeNoon()
{
    const SageCafe24ProbeTimeRange halfDay = SageCafe24ApiProbe::halfDayRange(QDate(2024, 11, 4));

    QCOMPARE(halfDay.m_start.toString(Qt::ISODate), QStringLiteral("2024-11-04T00:00:00+09:00"));
    QCOMPARE(halfDay.m_end.toString(Qt::ISODate), QStringLiteral("2024-11-04T11:59:59+09:00"));
}

void SageCafe24ApiProbeTest::ordersCountQueryEncodesOffsetTime()
{
    QCOMPARE(SageCafe24ApiProbe::ordersCountQuery(QStringLiteral("2024-11-04T00:00:00+09:00"),
                                                  QStringLiteral("2024-11-04T11:59:59+09:00")),
             QStringLiteral("start_date=2024-11-04T00%3A00%3A00%2B09%3A00&end_date=2024-11-04T11%3A59%3A59%2B09%3A00"));
    QCOMPARE(SageCafe24ApiProbe::ordersCountQuery(QStringLiteral("2024-11-04"), QStringLiteral("2024-11-04")),
             QStringLiteral("start_date=2024-11-04&end_date=2024-11-04"));
}

void SageCafe24ApiProbeTest::ordersQueryAsksOneOrderWithItems()
{
    QCOMPARE(SageCafe24ApiProbe::ordersQuery(QDate(2024, 10, 29), QDate(2024, 11, 4)),
             QStringLiteral("start_date=2024-10-29&end_date=2024-11-04&limit=1&embed=items"));
}

void SageCafe24ApiProbeTest::orderCountReadsCountField()
{
    QCOMPARE(SageCafe24ApiProbe::orderCount(QByteArray(R"({"count":42})")), std::optional<int>(42));
    QCOMPARE(SageCafe24ApiProbe::orderCount(QByteArray(R"({"error":{"code":400,"message":"bad"}})")),
             std::optional<int>());
}

void SageCafe24ApiProbeTest::firstOrderListsFieldNamesOnly()
{
    const QStringList paths =
        SageMallProbeReport::fieldPaths(SageCafe24ApiProbe::firstOrder(ordersShapedLikeApidocsGetOrders()));

    QCOMPARE(paths,
             QStringList({QStringLiteral("billing_name"), QStringLiteral("initial_order_amount.order_price_amount"),
                          QStringLiteral("initial_order_amount.shipping_fee"), QStringLiteral("items[].item_no"),
                          QStringLiteral("items[].product_name"), QStringLiteral("items[].product_price"),
                          QStringLiteral("order_date"), QStringLiteral("order_id"), QStringLiteral("payment_amount"),
                          QStringLiteral("payment_date"), QStringLiteral("shop_no")}));
    const QString joined = paths.join(QStringLiteral(", "));
    QVERIFY(!joined.contains(QStringLiteral("홍길동")));
    QVERIFY(!joined.contains(QStringLiteral("12000.00")));
    QVERIFY(!joined.contains(QStringLiteral("20241104-0000001")));
}

void SageCafe24ApiProbeTest::countComparisonNeedsBothCounts()
{
    QCOMPARE(SageCafe24ApiProbe::countComparison(5, 5), QStringLiteral("같음"));
    QCOMPARE(SageCafe24ApiProbe::countComparison(5, 2), QStringLiteral("다름"));
    QCOMPARE(SageCafe24ApiProbe::countComparison(5, std::nullopt), QStringLiteral("비교 불가"));
}

void SageCafe24ApiProbeTest::countComparisonIsNotComparableWhenDayHasNoOrders()
{
    QCOMPARE(SageCafe24ApiProbe::countComparison(0, 0), QStringLiteral("비교 불가 (하루 0건)"));
    QCOMPARE(SageCafe24ApiProbe::countComparison(std::nullopt, 0), QStringLiteral("비교 불가"));
}

void SageCafe24ApiProbeTest::runSkipsRemainingStepsWhenCanceled()
{
    static_assert(SAGE_TEST_CANCELED_PROBE_LIMIT_MS < SAGE_CAFE24_REQUEST_INTERVAL_MS);
    SageMallProbeReport report = makeReport(SageMall::Cafe24);
    const qsizetype headerLineCount = report.lines().size();
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    QElapsedTimer elapsed;
    elapsed.start();

    const bool isCompleted = SageCafe24ApiProbe::run(
        QStringLiteral("shop1"), QStringLiteral("token-1"), QByteArray("{}"), QDate(2026, 11, 11), limiter,
        []() { return true; }, report);

    QVERIFY(!isCompleted);
    QVERIFY(elapsed.elapsed() < SAGE_TEST_CANCELED_PROBE_LIMIT_MS);
    QCOMPARE(report.lines().size(), headerLineCount + SAGE_CAFE24_PROBE_TOKEN_KEYS.size());
}

QTEST_APPLESS_MAIN(SageCafe24ApiProbeTest)
#include "SageCafe24ApiProbeTest.moc"
