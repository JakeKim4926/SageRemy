#include "infra/mall/SageCafe24ApiProbe.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageCafe24ConnectionChecker.h"
#include "infra/mall/SageCafe24MallSalesSource.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"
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
    void visitorsQueryAsksOneDayByHour();
    void addVisitorsReplyListsTopKeysArrayCountAndLimitHeaders();
    void addVisitorsItemsListsFieldNamesAndHourRange();
    void addVisitorsItemsWritesStringHourType();
    void addVisitorsReplyWritesOnlyForbiddenLineFor403();
    void addVisitorsReplyReportsMissingArrayKey();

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
    QCOMPARE(report.lines().size(), headerLineCount + SAGE_CAFE24_PROBE_TOKEN_KEYS.size());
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
                          QStringLiteral("visitors/view hour 최소 ~ 최대: 없음 · 첫 항목 JSON 형 없음"),
                          QStringLiteral("not json: HTTP 200 · 최상위 키 없음 · 배열 없음")}));
}

QTEST_APPLESS_MAIN(SageCafe24ApiProbeTest)
#include "SageCafe24ApiProbeTest.moc"
