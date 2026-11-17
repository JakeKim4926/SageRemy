#include "infra/mall/SageCafe24ApiProbe.h"

#include "SageTestMallProbe.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageCafe24ConnectionChecker.h"
#include "infra/mall/SageCafe24MallSalesSource.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QByteArray>
#include <QDate>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QTest>

#include <optional>

using SageTestMallProbe::makeReport;
using SageTestMallProbe::SAGE_TEST_CANCELED_PROBE_LIMIT_MS;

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
    void countListComparisonComparesCountWithDistinctOrderIds_data();
    void countListComparisonComparesCountWithDistinctOrderIds();
    void runSkipsRemainingStepsWhenCanceled();
    void visitorsQueryAsksOneDayByHour();
    void addVisitorsReplyListsTopKeysArrayCountAndLimitHeaders();
    void addVisitorsItemsListsFieldNamesAndHourRange();
    void addVisitorsItemsWritesStringHourType();
    void addVisitorsReplyWritesOnlyForbiddenLineFor403();
    void addVisitorsReplyReportsMissingArrayKey();
    void orderAmountsSummaryCountsOrdersWhoseItemsAndShippingDifferFromPayment();
    void unknownOrderPlaceIdsListsOnlyUnknownCodes();
    void discountedItemsSummaryCountsLinesWithNonZeroDiscount();
    void beforePaymentItemsSummaryCountsBeforePaymentAndCanceledBeforePaymentLines();

private:
    static QByteArray ordersShapedLikeApidocsGetOrders();
    static QByteArray visitorsShapedLikeDocsVisitorsView();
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

QByteArray SageCafe24ApiProbeTest::visitorsShapedLikeDocsVisitorsView()
{
    return QByteArray(R"({
        "view": [
            {"date": "2026-11-11", "hour": 1, "visit_count": 32, "first_visit_count": 20, "re_visit_count": 12},
            {"date": "2026-11-11", "hour": 23, "visit_count": 5, "first_visit_count": 3, "re_visit_count": 2},
            {"date": "2026-11-11", "hour": 0, "visit_count": 7, "first_visit_count": 4, "re_visit_count": 3}
        ]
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

void SageCafe24ApiProbeTest::countListComparisonComparesCountWithDistinctOrderIds_data()
{
    QTest::addColumn<std::optional<int>>("count");
    QTest::addColumn<int>("listOrderCount");
    QTest::addColumn<QString>("expected");

    QTest::newRow("same") << std::optional<int>(2) << 2
                          << QStringLiteral("count 2 · 목록 order_id 2건(중복 제거) · 목록 덜 참(limit=1000) · 같음");
    QTest::newRow("different") << std::optional<int>(3) << 2
                               << QStringLiteral(
                                      "count 3 · 목록 order_id 2건(중복 제거) · 목록 덜 참(limit=1000) · 다름");
    QTest::newRow("no count") << std::optional<int>() << 2
                              << QStringLiteral(
                                     "count 없음 · 목록 order_id 2건(중복 제거) · 목록 덜 참(limit=1000) · 비교 불가");
    QTest::newRow("full list")
        << std::optional<int>(1500) << 1000
        << QStringLiteral("count 1500 · 목록 order_id 1000건(중복 제거) · 목록 꽉 참(limit=1000) · 비교 불가");
}

void SageCafe24ApiProbeTest::countListComparisonComparesCountWithDistinctOrderIds()
{
    QFETCH(std::optional<int>, count);
    QFETCH(int, listOrderCount);
    QFETCH(QString, expected);
    QJsonArray orders;
    for (int number = 1; number <= listOrderCount; ++number) {
        orders.append(QJsonObject{{QStringLiteral("order_id"), QStringLiteral("20261020-%1").arg(number)}});
    }
    if (listOrderCount < 1000) {
        orders.append(QJsonObject{{QStringLiteral("order_id"), QStringLiteral("20261020-1")}});
    }
    const QByteArray body =
        QJsonDocument(QJsonObject{{QStringLiteral("orders"), orders}}).toJson(QJsonDocument::Compact);

    QCOMPARE(SageCafe24ApiProbe::countListComparison(count, body), expected);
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
        SageCafe24ConnectionChecker::apiUrl, SageCafe24MallSalesSource::analyticsApiUrl, QStringLiteral("shop1"),
        QStringLiteral("token-1"), QByteArray("{}"), QDate(2026, 11, 11), limiter, []() { return true; }, report);

    QVERIFY(!isCompleted);
    QVERIFY(elapsed.elapsed() < SAGE_TEST_CANCELED_PROBE_LIMIT_MS);
    QCOMPARE(report.lines().size(), headerLineCount + SAGE_CAFE24_PROBE_TOKEN_KEYS.size() + 1);
    QCOMPARE(report.lines().constLast(), QStringLiteral("토큰 응답 필드 이름: 없음"));
}

void SageCafe24ApiProbeTest::visitorsQueryAsksOneDayByHour()
{
    QCOMPARE(SageCafe24ApiProbe::visitorsQuery(QStringLiteral("myshop"), QDate(2026, 11, 11)),
             QStringLiteral("mall_id=myshop&shop_no=1&start_date=2026-11-11&end_date=2026-11-11&format_type=hour&"
                            "device_type=total&limit=50"));
}

void SageCafe24ApiProbeTest::addVisitorsReplyListsTopKeysArrayCountAndLimitHeaders()
{
    SageMallProbeReport report = makeReport(SageMall::Cafe24);
    const qsizetype headerLineCount = report.lines().size();
    SageMallHttpReply reply;
    reply.m_status = 200;
    reply.m_body = visitorsShapedLikeDocsVisitorsView();
    reply.m_rateLimitHeaders = {{QByteArray("X-RateLimit-Remaining"), QByteArray("39")},
                                {QByteArray("X-RateLimit-Burst-Capacity"), QByteArray("40")}};

    SageCafe24ApiProbe::addVisitorsReply(QStringLiteral("visitors"), reply, report);

    QCOMPARE(report.lines().mid(headerLineCount),
             QStringList({QStringLiteral("visitors: HTTP 200 · 최상위 키 view · 배열 view 건수 3"),
                          QStringLiteral("visitors · 헤더 X-RateLimit-Remaining: 39"),
                          QStringLiteral("visitors · 헤더 X-RateLimit-Burst-Capacity: 40")}));
}

void SageCafe24ApiProbeTest::addVisitorsItemsListsFieldNamesAndHourRange()
{
    SageMallProbeReport report = makeReport(SageMall::Cafe24);
    const qsizetype headerLineCount = report.lines().size();

    SageCafe24ApiProbe::addVisitorsItems(visitorsShapedLikeDocsVisitorsView(), report);

    QCOMPARE(report.lines().mid(headerLineCount),
             QStringList({QStringLiteral("visitors/view 항목 필드 이름: date, first_visit_count, hour, "
                                         "re_visit_count, visit_count"),
                          QStringLiteral("visitors/view hour 최소 ~ 최대: 0 ~ 23 · 첫 항목 JSON 형 number")}));
    const QString joined = report.lines().mid(headerLineCount).join(QStringLiteral("\n"));
    QVERIFY(!joined.contains(QStringLiteral("32")));
    QVERIFY(!joined.contains(QStringLiteral("2026-11-11")));
}

void SageCafe24ApiProbeTest::addVisitorsItemsWritesStringHourType()
{
    SageMallProbeReport report = makeReport(SageMall::Cafe24);
    const qsizetype headerLineCount = report.lines().size();

    SageCafe24ApiProbe::addVisitorsItems(QByteArray(R"({"view": [{"hour": "09"}, {"hour": "17"}]})"), report);

    QCOMPARE(report.lines().mid(headerLineCount),
             QStringList({QStringLiteral("visitors/view 항목 필드 이름: hour"),
                          QStringLiteral("visitors/view hour 최소 ~ 최대: 9 ~ 17 · 첫 항목 JSON 형 string")}));
}

void SageCafe24ApiProbeTest::addVisitorsReplyWritesOnlyForbiddenLineFor403()
{
    SageMallProbeReport report = makeReport(SageMall::Cafe24);
    const qsizetype headerLineCount = report.lines().size();
    SageMallHttpReply reply;
    reply.m_status = 403;
    reply.m_body = QByteArray(R"({"error": {"code": 403, "message": "scope denied", "more_info": {}}})");
    reply.m_rateLimitHeaders = {{QByteArray("X-RateLimit-Remaining"), QByteArray("39")}};

    SageCafe24ApiProbe::addVisitorsReply(QStringLiteral("visitors"), reply, report);

    QCOMPARE(report.lines().mid(headerLineCount),
             QStringList({QStringLiteral("visitors: HTTP 403 · 권한 없음 또는 애널리틱스 미이용 · 오류 응답 "
                                         R"({"error": {"code": 403, "message": "scope denied", "more_info": {}}})")}));
}

void SageCafe24ApiProbeTest::addVisitorsReplyReportsMissingArrayKey()
{
    SageMallProbeReport report = makeReport(SageMall::Cafe24);
    const qsizetype headerLineCount = report.lines().size();
    SageMallHttpReply reply;
    reply.m_status = 200;
    reply.m_body = QByteArray(R"({"mall_id": "myshop", "count": 0})");
    SageMallHttpReply notJsonReply;
    notJsonReply.m_status = 200;
    notJsonReply.m_body = QByteArray("ok");

    SageCafe24ApiProbe::addVisitorsReply(QStringLiteral("visitors"), reply, report);
    SageCafe24ApiProbe::addVisitorsItems(reply.m_body, report);
    SageCafe24ApiProbe::addVisitorsReply(QStringLiteral("not json"), notJsonReply, report);

    QCOMPARE(report.lines().mid(headerLineCount),
             QStringList({QStringLiteral("visitors: HTTP 200 · 최상위 키 count, mall_id · 배열 없음"),
                          QStringLiteral("visitors/view 항목 필드 이름: 없음"),
                          QStringLiteral("visitors/view hour 최소 ~ 최대: 없음 · 첫 항목 JSON 형 missing"),
                          QStringLiteral("not json: HTTP 200 · 최상위 키 없음 · 배열 없음")}));
}

void SageCafe24ApiProbeTest::orderAmountsSummaryCountsOrdersWhoseItemsAndShippingDifferFromPayment()
{
    const QByteArray body = QByteArray(R"({"orders":[)"
                                       R"({"order_id":"1","initial_order_amount":{"shipping_fee":"2500.00",)"
                                       R"("shipping_fee_discount_amount":"0.00","coupon_shipping_fee_amount":"0.00",)"
                                       R"("payment_amount":"12500.00","order_price_amount":"10000.00"},)"
                                       R"("items":[{"payment_amount":"4000.00"},{"payment_amount":"6000.00"}]},)"
                                       R"({"order_id":"2","initial_order_amount":{"shipping_fee":"2500.00",)"
                                       R"("shipping_fee_discount_amount":"0.00","coupon_shipping_fee_amount":"0.00",)"
                                       R"("payment_amount":"9500.00","order_price_amount":"10000.00",)"
                                       R"("points_spent_amount":"3000.00","membership_discount_amount":"0.00"},)"
                                       R"("items":[{"payment_amount":"10000.00"}]},)"
                                       R"({"order_id":"3","initial_order_amount":{"shipping_fee":"0.00",)"
                                       R"("shipping_fee_discount_amount":"0.00","coupon_shipping_fee_amount":"0.00",)"
                                       R"("payment_amount":"5000.00"},"items":[{"payment_amount":null}]}]})");

    QCOMPARE(SageCafe24ApiProbe::orderAmountsSummary(body),
             QStringLiteral("주문 3건 · 품주 payment_amount 합 + 배송비가 initial_order_amount.payment_amount과 다른 "
                            "주문 1건 · 비교 불가 1건 · 다른 주문에서 0이 아닌 그 밖의 initial_order_amount 필드 "
                            "order_price_amount, points_spent_amount"));
}

void SageCafe24ApiProbeTest::unknownOrderPlaceIdsListsOnlyUnknownCodes()
{
    const QByteArray body = QByteArray(R"({"orders":[{"order_place_id":"cafe24"},{"order_place_id":"shopn"},)"
                                       R"({"order_place_id":"NCHECKOUT"},{"order_place_id":"newmarket"},)"
                                       R"({"order_place_id":"newmarket"},{"order_place_id":"inpark"},{},)"
                                       R"({"order_place_id":"talkstore"}]})");

    QCOMPARE(SageCafe24ApiProbe::unknownOrderPlaceIds(body), QStringLiteral("newmarket, talkstore"));
    QCOMPARE(SageCafe24ApiProbe::unknownOrderPlaceIds(QByteArray(R"({"orders":[{"order_place_id":"mobile"}]})")),
             QStringLiteral("없음"));
}

void SageCafe24ApiProbeTest::discountedItemsSummaryCountsLinesWithNonZeroDiscount()
{
    const QByteArray body = QByteArray(R"({"orders":[{"items":[)"
                                       R"({"additional_discount_price":"0.00","coupon_discount_price":"0.00"},)"
                                       R"({"additional_discount_price":"1000.00"},)"
                                       R"({"app_item_discount_amount":null,"coupon_discount_price":"500.00"}]},)"
                                       R"({"items":[{"additional_discount_price":""}]}]})");

    QCOMPARE(SageCafe24ApiProbe::discountedItemsSummary(body), QStringLiteral("2줄 / 전체 4줄"));
}

void SageCafe24ApiProbeTest::beforePaymentItemsSummaryCountsBeforePaymentAndCanceledBeforePaymentLines()
{
    const QByteArray body = QByteArray(R"({"orders":[{"items":[)"
                                       R"({"order_status":"N00"},{"order_status":"N02"},{"order_status":"N10"},)"
                                       R"({"order_status":"C47"}]},)"
                                       R"({"items":[{"order_status":"C49"},{"order_status":"C40"},{}]}]})");

    QCOMPARE(SageCafe24ApiProbe::beforePaymentItemsSummary(body),
             QStringLiteral("결제 전 2줄 · 입금전취소 2줄 / 전체 7줄"));
    QCOMPARE(SageCafe24ApiProbe::beforePaymentItemsSummary(QByteArray(R"({"orders":[]})")),
             QStringLiteral("결제 전 0줄 · 입금전취소 0줄 / 전체 0줄"));
}

QTEST_APPLESS_MAIN(SageCafe24ApiProbeTest)
#include "SageCafe24ApiProbeTest.moc"
