#include "infra/mall/SageCoupangApiProbe.h"

#include "SageTestMallProbe.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageCoupangConnectionChecker.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QElapsedTimer>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>

#include <optional>

using SageTestMallProbe::makeReport;
using SageTestMallProbe::SAGE_TEST_CANCELED_PROBE_LIMIT_MS;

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
    void rocketGrowthSummaryCountsKstPaidDatesAndRepeatedOrderItemKeys();
    void rocketGrowthSummaryCountsZeroQuantityAndZeroPriceLines();
    void orderIdsReadOrderIdOfEveryOrder();
    void rocketGrowthFieldNamesListTopAndFirstItemNamesOnly();
    void nextTokenIsEmptyWhenMissingOrNull();
    void overlapSummaryCountsSharedOrderIds();
    void returnRequestsQueryUsesTimeFrameWithoutPaging();
    void returnRequestsSummaryCountsRowsAndOverlaps();
    void returnRequestFieldNamesListNamesOnly();
    void runSkipsRemainingStepsWhenCanceled();

private:
    static QByteArray orderSheetsShapedLikeV5PagingByDayDocs();
    static QByteArray rocketGrowthOrdersShapedLikeDocs();
    static QByteArray returnRequestsShapedLikeDocs();
};

QByteArray SageCoupangApiProbeTest::returnRequestsShapedLikeDocs()
{
    return QByteArray(R"({
        "code": 200,
        "message": "OK",
        "data": [
            {
                "receiptId": 365937,
                "orderId": 31000000001,
                "receiptType": "CANCEL",
                "receiptStatus": "CANCEL_REQUEST",
                "createdAt": "2026-11-10T10:00:00",
                "requesterName": "홍길동",
                "requesterPhoneNumber": "010-1234-5678",
                "requesterAddress": "서울특별시 종로구 1",
                "cancelCountSum": 1,
                "returnItems": [
                    {"vendorItemId": 70001, "vendorItemName": "상품B", "cancelCount": 1, "purchaseCount": 2,
                     "shipmentBoxId": 0, "releaseStatus": "N"}
                ]
            },
            {"receiptId": 365938, "orderId": 9100000001, "returnItems": []},
            {"receiptId": 365939, "orderId": 9100000002, "returnItems": []}
        ],
        "nextToken": ""
    })");
}

QByteArray SageCoupangApiProbeTest::rocketGrowthOrdersShapedLikeDocs()
{
    return QByteArray(R"({
        "code": 200,
        "message": "SUCCESS",
        "data": [
            {
                "orderId": 31000000001,
                "vendorId": "A00012345",
                "paidAt": 1746093162000,
                "orderItems": [
                    {"vendorItemId": 70001, "productName": "상품B", "salesQuantity": 2,
                     "unitSalesPrice": "27800", "currency": "KRW"},
                    {"vendorItemId": 70002, "productName": "상품C", "salesQuantity": 1,
                     "unitSalesPrice": "5000", "currency": "KRW", "extra": "x"}
                ]
            },
            {
                "orderId": 31000000002,
                "vendorId": "A00012345",
                "paidAt": 1746093163000,
                "orderItems": []
            }
        ],
        "nextToken": null
    })");
}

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
    QCOMPARE(SageCoupangConnectionChecker::rocketGrowthOrdersPath(QStringLiteral("A00012345")),
             QStringLiteral("/v2/providers/rg_open_api/apis/api/v1/vendors/A00012345/rg/orders"));
    QCOMPARE(SageCoupangApiProbe::rocketGrowthOrdersQuery(QDate(2024, 11, 4), QString()),
             QStringLiteral("paidDateFrom=20241104&paidDateTo=20241104"));
    QCOMPARE(SageCoupangApiProbe::rocketGrowthOrdersQuery(QDate(2024, 11, 4), QStringLiteral("rg+2")),
             QStringLiteral("paidDateFrom=20241104&paidDateTo=20241104&nextToken=rg%2B2"));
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
             QStringLiteral("건수 2 · paidAt(KST) 날짜별 읽을 수 없음 2건 · "
                            "한 응답 안에서 같은 orderId+vendorItemId 키가 다시 나온 수 0 · "
                            "salesQuantity 0인 줄 0 · unitSalesPrice 0인 줄 0"));
    QCOMPARE(SageCoupangApiProbe::rocketGrowthSummary(QByteArray(R"({"code":"SUCCESS","data":[]})")),
             QStringLiteral(
                 "건수 0 · paidAt(KST) 날짜별 없음 · 한 응답 안에서 같은 orderId+vendorItemId 키가 다시 나온 수 0 · "
                 "salesQuantity 0인 줄 0 · unitSalesPrice 0인 줄 0"));
    QCOMPARE(SageCoupangApiProbe::rocketGrowthSummary(QByteArray(R"({"message":"unknown","code":"ERROR"})")),
             QStringLiteral("data 배열 없음 · 최상위 필드 code, message"));
}

void SageCoupangApiProbeTest::rocketGrowthSummaryCountsKstPaidDatesAndRepeatedOrderItemKeys()
{
    const qint64 lateNight = QDateTime(QDate(2026, 11, 16), QTime(23, 30), kstTimeZone()).toMSecsSinceEpoch();
    const qint64 afterMidnight = QDateTime(QDate(2026, 11, 17), QTime(0, 10), kstTimeZone()).toMSecsSinceEpoch();
    const QByteArray body =
        QString::fromLatin1(
            R"({"data":[)"
            R"({"orderId":1,"paidAt":%1,"orderItems":[{"vendorItemId":70001},{"vendorItemId":70001},{"vendorItemId":70002}]},)"
            R"({"orderId":"1","paidAt":%2,"orderItems":[{"vendorItemId":"70001"}]},)"
            R"({"orderId":2,"paidAt":%2,"orderItems":[{"vendorItemId":70001}]},)"
            R"({"orderId":3,"paidAt":"2026-11-17T00:20:00","orderItems":[]}],"nextToken":null})")
            .arg(lateNight)
            .arg(afterMidnight)
            .toLatin1();

    QCOMPARE(SageCoupangApiProbe::rocketGrowthSummary(body),
             QStringLiteral("건수 4 · paidAt(KST) 날짜별 2026-11-16 1건, 2026-11-17 2건, 읽을 수 없음 1건 · "
                            "한 응답 안에서 같은 orderId+vendorItemId 키가 다시 나온 수 2 · "
                            "salesQuantity 0인 줄 0 · unitSalesPrice 0인 줄 0"));
}

void SageCoupangApiProbeTest::rocketGrowthSummaryCountsZeroQuantityAndZeroPriceLines()
{
    const QByteArray body =
        QByteArray(R"({"data":[{"orderId":1,"paidAt":1,"orderItems":[)"
                   R"({"vendorItemId":1,"salesQuantity":0,"unitSalesPrice":"27800"},)"
                   R"({"vendorItemId":2,"salesQuantity":1,"unitSalesPrice":"0"},)"
                   R"({"vendorItemId":3,"salesQuantity":0,"unitSalesPrice":"0.00"},)"
                   R"({"vendorItemId":4,"salesQuantity":2,"unitSalesPrice":"100"}]}],"nextToken":null})");

    QVERIFY2(SageCoupangApiProbe::rocketGrowthSummary(body).endsWith(
                 QStringLiteral(" · salesQuantity 0인 줄 2 · unitSalesPrice 0인 줄 2")),
             qPrintable(SageCoupangApiProbe::rocketGrowthSummary(body)));
}

void SageCoupangApiProbeTest::orderIdsReadOrderIdOfEveryOrder()
{
    QCOMPARE(SageCoupangApiProbe::orderIds(orderSheetsShapedLikeV5PagingByDayDocs()),
             QSet<QString>({QStringLiteral("9100041863244"), QStringLiteral("9100041863245")}));
    QCOMPARE(SageCoupangApiProbe::orderIds(rocketGrowthOrdersShapedLikeDocs()),
             QSet<QString>({QStringLiteral("31000000001"), QStringLiteral("31000000002")}));
    QVERIFY(SageCoupangApiProbe::orderIds(QByteArray(R"({"code":"ERROR"})")).isEmpty());
}

void SageCoupangApiProbeTest::rocketGrowthFieldNamesListTopAndFirstItemNamesOnly()
{
    const QStringList paths =
        SageMallProbeReport::fieldPaths(SageCoupangApiProbe::firstOrder(rocketGrowthOrdersShapedLikeDocs()));

    QCOMPARE(paths,
             QStringList({QStringLiteral("orderId"), QStringLiteral("orderItems[].currency"),
                          QStringLiteral("orderItems[].productName"), QStringLiteral("orderItems[].salesQuantity"),
                          QStringLiteral("orderItems[].unitSalesPrice"), QStringLiteral("orderItems[].vendorItemId"),
                          QStringLiteral("paidAt"), QStringLiteral("vendorId")}));
    const QString joined = paths.join(QStringLiteral(", "));
    QVERIFY(!joined.contains(QStringLiteral("31000000001")));
    QVERIFY(!joined.contains(QStringLiteral("27800")));
    QVERIFY(!joined.contains(QStringLiteral("상품B")));
    QVERIFY(!SageCoupangApiProbe::firstOrder(QByteArray(R"({"data":[]})")).isObject());
}

void SageCoupangApiProbeTest::nextTokenIsEmptyWhenMissingOrNull()
{
    QCOMPARE(SageCoupangApiProbe::nextToken(QByteArray(R"({"data":[],"nextToken":"rg-2"})")), QStringLiteral("rg-2"));
    QVERIFY(SageCoupangApiProbe::nextToken(QByteArray(R"({"data":[],"nextToken":null})")).isEmpty());
    QVERIFY(SageCoupangApiProbe::nextToken(QByteArray(R"({"data":[]})")).isEmpty());
}

void SageCoupangApiProbeTest::overlapSummaryCountsSharedOrderIds()
{
    QCOMPARE(SageCoupangApiProbe::overlapSummary({QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3")},
                                                 {QStringLiteral("3"), QStringLiteral("4")}),
             QStringLiteral("로켓그로스 3건 · 발주서 2건 · 겹침 1건"));
    QCOMPARE(SageCoupangApiProbe::overlapSummary({}, {}), QStringLiteral("로켓그로스 0건 · 발주서 0건 · 겹침 0건"));
}

void SageCoupangApiProbeTest::returnRequestsQueryUsesTimeFrameWithoutPaging()
{
    const QDateTime from(QDate(2026, 11, 4), QTime(0, 0), kstTimeZone());
    const QDateTime to(QDate(2026, 11, 11), QTime(0, 0), kstTimeZone());

    QCOMPARE(SageCoupangApiProbe::returnRequestsPath(QStringLiteral("A00012345")),
             QStringLiteral("/v2/providers/openapi/apis/api/v6/vendors/A00012345/returnRequests"));
    QCOMPARE(SageCoupangApiProbe::returnRequestsQuery(from, to, QStringLiteral("cancelType"), QStringLiteral("CANCEL")),
             QStringLiteral("searchType=timeFrame&createdAtFrom=2026-11-04T00%3A00&createdAtTo=2026-11-11T00%3A00"
                            "&cancelType=CANCEL"));
    QCOMPARE(SageCoupangApiProbe::returnRequestsQuery(from.toUTC(), to.toUTC(), QStringLiteral("status"),
                                                      QStringLiteral("UC")),
             QStringLiteral("searchType=timeFrame&createdAtFrom=2026-11-04T00%3A00&createdAtTo=2026-11-11T00%3A00"
                            "&status=UC"));
}

void SageCoupangApiProbeTest::returnRequestsSummaryCountsRowsAndOverlaps()
{
    QCOMPARE(SageCoupangApiProbe::returnRequestsSummary(
                 returnRequestsShapedLikeDocs(), QDate(2026, 11, 10),
                 QSet<QString>({QStringLiteral("31000000001"), QStringLiteral("31000000005")}),
                 QSet<QString>({QStringLiteral("9100000001"), QStringLiteral("9100000002"), QStringLiteral("7")})),
             QStringLiteral("건수 3 · 로켓그로스 paidDateFrom=20261110 paidDateTo=20261111 응답 주문번호 겹침 1 · "
                            "발주서 2026-11-09 ~ 2026-11-10 조회 주문번호 겹침 2"));
    QCOMPARE(
        SageCoupangApiProbe::returnRequestsSummary(QByteArray(R"({"code":200,"data":[]})"), QDate(2026, 11, 10),
                                                   std::nullopt, QSet<QString>()),
        QStringLiteral("건수 0 · 로켓그로스 paidDateFrom=20261110 paidDateTo=20261111 응답 주문번호 겹침 비교 불가 · "
                       "발주서 2026-11-09 ~ 2026-11-10 조회 주문번호 겹침 0"));
}

void SageCoupangApiProbeTest::returnRequestFieldNamesListNamesOnly()
{
    const QStringList paths =
        SageMallProbeReport::fieldPaths(SageCoupangApiProbe::firstOrder(returnRequestsShapedLikeDocs()));

    QVERIFY(paths.contains(QStringLiteral("orderId")));
    QVERIFY(paths.contains(QStringLiteral("requesterName")));
    QVERIFY(paths.contains(QStringLiteral("returnItems[].vendorItemId")));
    QVERIFY(paths.contains(QStringLiteral("returnItems[].cancelCount")));
    const QString joined = paths.join(QStringLiteral(", "));
    QVERIFY(!joined.contains(QStringLiteral("홍길동")));
    QVERIFY(!joined.contains(QStringLiteral("010-1234-5678")));
    QVERIFY(!joined.contains(QStringLiteral("서울특별시")));
    QVERIFY(!joined.contains(QStringLiteral("31000000001")));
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
        SAGE_COUPANG_API_HOST, credentials, QDate(2026, 11, 11), limiter, limiter, []() { return true; }, report);

    QVERIFY(!isCompleted);
    QVERIFY(elapsed.elapsed() < SAGE_TEST_CANCELED_PROBE_LIMIT_MS);
    QCOMPARE(report.lines(), headerLines);
}

QTEST_APPLESS_MAIN(SageCoupangApiProbeTest)
#include "SageCoupangApiProbeTest.moc"
