#include "infra/mall/SageCoupangApiProbe.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageCoupangConnectionChecker.h"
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

namespace {

constexpr qint64 SAGE_TEST_CANCELED_PROBE_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 4;

SageMallProbeReport makeReport(SageMall mall)
{
    return SageMallProbeReport(mall, QDateTime(QDate(2026, 11, 11), QTime(9, 0)), QStringLiteral("0.1.0"));
}

}

class SageCoupangApiProbeTest : public QObject
{
    Q_OBJECT

private slots:
    void ordersQueryUsesKstDayStatusAndPageSize();
    void rocketGrowthPathAndQueryUsePaidDate();
    void readPageCountsOrderSheetsAndNextToken();
    void readPageCountsOrderedAtAndPaidAtInsideWindow();
    void readPageListsOrderSheetFieldNamesOnly();
    void isInKstDayChecksKstBoundaries_data();
    void isInKstDayChecksKstBoundaries();
    void rocketGrowthSummaryCountsDataOrListsTopFields();
    void runSkipsRemainingStepsWhenCanceled();

private:
    static QByteArray orderSheetsShapedLikeV5PagingByDayDocs();
};

QByteArray SageCoupangApiProbeTest::orderSheetsShapedLikeV5PagingByDayDocs()
{
    return QByteArray(R"({
        "code": 200,
        "message": "OK",
        "data": [
            {
                "shipmentBoxId": 642538970006401429,
                "orderId": 9100041863244,
                "orderedAt": "2024-11-04T23:58:10.123456+09:00",
                "orderer": {"name": "홍길동", "email": "orderer@example.com"},
                "paidAt": "2024-11-05T00:00:30.654321+09:00",
                "status": "ACCEPT",
                "shippingPrice": {"currencyCode": "KRW", "units": 2500, "nanos": 0},
                "orderItems": [{
                    "vendorItemName": "상품A",
                    "shippingCount": 1,
                    "salesPrice": {"currencyCode": "KRW", "units": 12000, "nanos": 0}
                }]
            },
            {
                "shipmentBoxId": 642538970006401430,
                "orderId": 9100041863245,
                "orderedAt": "2024-11-04T10:00:00",
                "paidAt": "2024-11-04T10:01:00",
                "status": "ACCEPT"
            }
        ],
        "nextToken": "2"
    })");
}

void SageCoupangApiProbeTest::ordersQueryUsesKstDayStatusAndPageSize()
{
    QCOMPARE(SageCoupangApiProbe::ordersQuery(QDate(2024, 11, 4), QStringLiteral("FINAL_DELIVERY"), 100),
             QStringLiteral("createdAtFrom=2024-11-04%2B09%3A00&createdAtTo=2024-11-04%2B09%3A00"
                            "&status=FINAL_DELIVERY&maxPerPage=100"));
}

void SageCoupangApiProbeTest::rocketGrowthPathAndQueryUsePaidDate()
{
    QCOMPARE(SageCoupangApiProbe::rocketGrowthOrdersPath(QStringLiteral("A00012345")),
             QStringLiteral("/v2/providers/rg_open_api/apis/api/v1/vendors/A00012345/rg/orders"));
    QCOMPARE(SageCoupangApiProbe::rocketGrowthOrdersQuery(QDate(2024, 11, 4)),
             QStringLiteral("paidDateFrom=20241104&paidDateTo=20241104"));
}

void SageCoupangApiProbeTest::readPageCountsOrderSheetsAndNextToken()
{
    const SageCoupangProbePage page =
        SageCoupangApiProbe::readPage(orderSheetsShapedLikeV5PagingByDayDocs(), QDate(2024, 11, 4));

    QCOMPARE(page.m_count, 2);
    QVERIFY(page.m_hasNextToken);
    QVERIFY(
        !SageCoupangApiProbe::readPage(QByteArray(R"({"data":[],"nextToken":""})"), QDate(2024, 11, 4)).m_hasNextToken);
}

void SageCoupangApiProbeTest::readPageCountsOrderedAtAndPaidAtInsideWindow()
{
    const SageCoupangProbePage page =
        SageCoupangApiProbe::readPage(orderSheetsShapedLikeV5PagingByDayDocs(), QDate(2024, 11, 4));

    QCOMPARE(page.m_orderedAtInWindowCount, 2);
    QCOMPARE(page.m_paidAtInWindowCount, 1);
}

void SageCoupangApiProbeTest::readPageListsOrderSheetFieldNamesOnly()
{
    const SageCoupangProbePage page =
        SageCoupangApiProbe::readPage(orderSheetsShapedLikeV5PagingByDayDocs(), QDate(2024, 11, 4));

    const QStringList paths = SageMallProbeReport::fieldPaths(page.m_firstOrderSheet);

    QCOMPARE(
        paths,
        QStringList({QStringLiteral("orderId"), QStringLiteral("orderItems[].salesPrice.currencyCode"),
                     QStringLiteral("orderItems[].salesPrice.nanos"), QStringLiteral("orderItems[].salesPrice.units"),
                     QStringLiteral("orderItems[].shippingCount"), QStringLiteral("orderItems[].vendorItemName"),
                     QStringLiteral("orderedAt"), QStringLiteral("orderer.email"), QStringLiteral("orderer.name"),
                     QStringLiteral("paidAt"), QStringLiteral("shipmentBoxId"),
                     QStringLiteral("shippingPrice.currencyCode"), QStringLiteral("shippingPrice.nanos"),
                     QStringLiteral("shippingPrice.units"), QStringLiteral("status")}));
    const QString joined = paths.join(QStringLiteral(", "));
    QVERIFY(!joined.contains(QStringLiteral("홍길동")));
    QVERIFY(!joined.contains(QStringLiteral("orderer@example.com")));
    QVERIFY(!joined.contains(QStringLiteral("9100041863244")));
    QVERIFY(!joined.contains(QStringLiteral("12000")));
}

void SageCoupangApiProbeTest::isInKstDayChecksKstBoundaries_data()
{
    QTest::addColumn<QString>("dateTimeText");
    QTest::addColumn<bool>("isInside");

    QTest::newRow("kst day start") << QStringLiteral("2024-11-04T00:00:00+09:00") << true;
    QTest::newRow("kst day before") << QStringLiteral("2024-11-03T23:59:59+09:00") << false;
    QTest::newRow("kst next day start") << QStringLiteral("2024-11-05T00:00:00+09:00") << false;
    QTest::newRow("utc equal to kst start") << QStringLiteral("2024-11-03T15:00:00Z") << true;
    QTest::newRow("utc equal to kst next day") << QStringLiteral("2024-11-04T15:00:00Z") << false;
    QTest::newRow("microseconds with offset") << QStringLiteral("2024-11-04T12:00:00.123456+09:00") << true;
    QTest::newRow("no offset read as kst") << QStringLiteral("2024-11-04T23:59:59") << true;
    QTest::newRow("empty") << QString() << false;
    QTest::newRow("not a time") << QStringLiteral("yesterday") << false;
}

void SageCoupangApiProbeTest::isInKstDayChecksKstBoundaries()
{
    QFETCH(QString, dateTimeText);
    QFETCH(bool, isInside);

    QCOMPARE(SageCoupangApiProbe::isInKstDay(dateTimeText, QDate(2024, 11, 4)), isInside);
}

void SageCoupangApiProbeTest::rocketGrowthSummaryCountsDataOrListsTopFields()
{
    QCOMPARE(SageCoupangApiProbe::rocketGrowthSummary(
                 QByteArray(R"({"code":"SUCCESS","data":[{"orderId":1},{"orderId":2}],"nextToken":null})")),
             QStringLiteral("건수 2"));
    QCOMPARE(SageCoupangApiProbe::rocketGrowthSummary(QByteArray(R"({"message":"unknown","code":"ERROR"})")),
             QStringLiteral("data 배열 없음 · 최상위 필드 code, message"));
}

void SageCoupangApiProbeTest::runSkipsRemainingStepsWhenCanceled()
{
    static_assert(SAGE_TEST_CANCELED_PROBE_LIMIT_MS < SAGE_COUPANG_REQUEST_INTERVAL_MS);
    SageMallProbeReport report = makeReport(SageMall::Coupang);
    const QStringList headerLines = report.lines();
    const SageCoupangCredentials credentials{QStringLiteral("A00012345"), QStringLiteral("access-1"),
                                             QStringLiteral("secret-1")};
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    QElapsedTimer elapsed;
    elapsed.start();

    const bool isCompleted = SageCoupangApiProbe::run(
        SAGE_COUPANG_API_HOST, credentials, QDate(2026, 11, 11), limiter, []() { return true; }, report);

    QVERIFY(!isCompleted);
    QVERIFY(elapsed.elapsed() < SAGE_TEST_CANCELED_PROBE_LIMIT_MS);
    QCOMPARE(report.lines(), headerLines);
}

QTEST_APPLESS_MAIN(SageCoupangApiProbeTest)
#include "SageCoupangApiProbeTest.moc"
