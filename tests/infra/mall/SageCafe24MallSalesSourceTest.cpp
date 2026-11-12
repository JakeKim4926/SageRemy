#include "infra/mall/SageCafe24MallSalesSource.h"

#include "SageTestMallServer.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/mall/SageCafe24AccessTokenSource.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QMap>
#include <QObject>
#include <QSet>
#include <QString>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>
#include <QUrl>

#include <functional>

using SageTestMallServer::SageTestServedRequests;
using SageTestMallServer::serveResponses;

namespace {

const QString SAGE_TEST_ORDER_ID = QStringLiteral("20261020-0000001");
const QByteArray SAGE_TEST_TOKEN_REQUEST_LINE = QByteArray("POST /api/v2/oauth/token HTTP/1.1");

QJsonObject orderAmount(const QString& shippingFee, const QString& shippingFeeDiscount,
                        const QString& couponShippingFee)
{
    return QJsonObject{{QStringLiteral("order_price_amount"), QStringLiteral("30000.00")},
                       {QStringLiteral("shipping_fee"), shippingFee},
                       {QStringLiteral("coupon_discount_price"), QStringLiteral("0.00")},
                       {QStringLiteral("coupon_shipping_fee_amount"), couponShippingFee},
                       {QStringLiteral("shipping_fee_discount_amount"), shippingFeeDiscount},
                       {QStringLiteral("payment_amount"), QStringLiteral("32500.00")}};
}

QJsonObject orderItem(const QString& paymentAmount, int quantity, const QString& orderStatus, int claimQuantity)
{
    return QJsonObject{{QStringLiteral("order_item_code"), QStringLiteral("20261020-0000001-01")},
                       {QStringLiteral("product_price"), QStringLiteral("30000.00")},
                       {QStringLiteral("option_price"), QStringLiteral("0.00")},
                       {QStringLiteral("coupon_discount_price"), QStringLiteral("0.00")},
                       {QStringLiteral("additional_discount_price"), QStringLiteral("1000.00")},
                       {QStringLiteral("payment_amount"), paymentAmount},
                       {QStringLiteral("quantity"), quantity},
                       {QStringLiteral("order_status"), orderStatus},
                       {QStringLiteral("claim_quantity"), claimQuantity},
                       {QStringLiteral("status_code"), QStringLiteral("N1")}};
}

QJsonObject paidItem(const QString& paymentAmount)
{
    return orderItem(paymentAmount, 1, QStringLiteral("N40"), 0);
}

QJsonObject order(const QString& orderId, const QString& paymentDate, const QList<QJsonObject>& items)
{
    QJsonArray itemArray;
    for (const QJsonObject& item : items) {
        itemArray.append(item);
    }
    return QJsonObject{{QStringLiteral("shop_no"), 1},
                       {QStringLiteral("order_id"), orderId},
                       {QStringLiteral("market_id"), QStringLiteral("self")},
                       {QStringLiteral("order_place_id"), QStringLiteral("self")},
                       {QStringLiteral("paid"), QStringLiteral("T")},
                       {QStringLiteral("canceled"), QStringLiteral("F")},
                       {QStringLiteral("order_date"), paymentDate},
                       {QStringLiteral("payment_date"), paymentDate},
                       {QStringLiteral("initial_order_amount"),
                        orderAmount(QStringLiteral("2500.00"), QStringLiteral("0.00"), QStringLiteral("0.00"))},
                       {QStringLiteral("actual_order_amount"),
                        orderAmount(QStringLiteral("2500.00"), QStringLiteral("0.00"), QStringLiteral("0.00"))},
                       {QStringLiteral("items"), itemArray}};
}

QJsonObject paidOrder(const QString& orderId, const QString& paymentDate, const QString& paymentAmount)
{
    return order(orderId, paymentDate, {paidItem(paymentAmount)});
}

QJsonObject withValue(const QJsonObject& object, const QString& key, const QJsonValue& value)
{
    QJsonObject changed = object;
    changed.insert(key, value);
    return changed;
}

QByteArray ordersPage(const QList<QJsonObject>& orders)
{
    QJsonArray orderArray;
    for (const QJsonObject& item : orders) {
        orderArray.append(item);
    }
    return QJsonDocument(QJsonObject{{QStringLiteral("orders"), orderArray}}).toJson(QJsonDocument::Compact);
}

QByteArray generatedOrdersPage(int firstNumber, int orderCount, const QString& paymentDate)
{
    QList<QJsonObject> orders;
    for (int number = firstNumber; number < firstNumber + orderCount; ++number) {
        orders.append(withValue(paidOrder(QStringLiteral("20261020-%1").arg(number, 7, 10, QLatin1Char('0')),
                                          paymentDate, QStringLiteral("1000.00")),
                                QStringLiteral("initial_order_amount"),
                                orderAmount(QStringLiteral("0.00"), QStringLiteral("0.00"), QStringLiteral("0.00"))));
    }
    return ordersPage(orders);
}

QByteArray otherDayOrdersPage(int orderCount)
{
    QList<QJsonObject> orders;
    for (int number = 1; number <= orderCount; ++number) {
        orders.append(QJsonObject{{QStringLiteral("order_id"), QStringLiteral("20261021-%1").arg(number)},
                                  {QStringLiteral("payment_date"), QStringLiteral("2026-10-21T10:00:00+09:00")}});
    }
    return ordersPage(orders);
}

QList<SageSalesDayDto> requestedDays(const QDate& firstDate, const QDate& lastDate)
{
    QList<SageSalesDayDto> days;
    for (QDate date = firstDate; date <= lastDate; date = date.addDays(1)) {
        SageSalesDayDto day;
        day.m_date = date;
        day.m_hourBins = QList<SageSalesBinDto>(24);
        day.m_isVisitorsProvided = false;
        days.append(day);
    }
    return days;
}

QDateTime kstDateTime(const QDate& date, const QTime& time)
{
    return QDateTime(date, time, kstTimeZone());
}

QDateTime testUntil()
{
    return kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5));
}

QDateTime pastUntil()
{
    return kstDateTime(QDate(2026, 10, 25), QTime(9, 0));
}

bool addOrdersOfDay(const QByteArray& body, QList<SageSalesDayDto>& days, QString& error)
{
    QSet<QString> seenOrderIds;
    qsizetype orderCount = 0;
    return SageCafe24MallSalesSource::addOrders(body, testUntil(), seenOrderIds, days, orderCount, error);
}

QByteArray tokenBody(const QString& accessToken, const QString& refreshToken)
{
    return QJsonDocument(
               QJsonObject{{QStringLiteral("access_token"), accessToken},
                           {QStringLiteral("expires_at"), QStringLiteral("2018-01-08T19:15:21.981")},
                           {QStringLiteral("refresh_token"), refreshToken},
                           {QStringLiteral("refresh_token_expires_at"), QStringLiteral("2018-01-22T17:15:22.083")},
                           {QStringLiteral("issued_at"), QStringLiteral("2018-01-08T17:15:22.083")}})
        .toJson(QJsonDocument::Compact);
}

QByteArray httpResponse(const QByteArray& statusLine, const QByteArray& body)
{
    return QByteArray("HTTP/1.1 ") + statusLine +
           "\r\nContent-Type: application/json\r\nContent-Length: " + QByteArray::number(body.size()) +
           "\r\nConnection: close\r\n\r\n" + body;
}

QByteArray okResponse(const QByteArray& body)
{
    return httpResponse(QByteArray("200 OK"), body);
}

QByteArray tokenResponse(const QString& accessToken, const QString& refreshToken)
{
    return okResponse(tokenBody(accessToken, refreshToken));
}

QByteArray unauthorizedResponse()
{
    return httpResponse(QByteArray("401 Unauthorized"),
                        QByteArray("{\"error\":{\"code\":401,\"message\":\"Invalid access_token\"}}"));
}

bool saveCafe24Keys(const SageMallSettingsRepository& settings)
{
    QString error;
    return settings.saveCredentials(SageMall::Cafe24,
                                    {{SAGE_MALL_KEY_MALL_ID, QStringLiteral("myshop")},
                                     {SAGE_MALL_KEY_CLIENT_ID, QStringLiteral("client-1")},
                                     {SAGE_MALL_KEY_CLIENT_SECRET, QStringLiteral("secret-1")},
                                     {SAGE_MALL_KEY_REFRESH_TOKEN, QStringLiteral("refresh-1")}},
                                    error);
}

std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>
localApiUrl(const QTcpServer& server)
{
    const quint16 port = server.serverPort();
    return [port](const QString&, const QString& path, QUrl& outUrl, QString&) {
        outUrl = QUrl(QStringLiteral("http://127.0.0.1:%1%2").arg(QString::number(port), path));
        return true;
    };
}

std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)> unusedApiUrl()
{
    return [](const QString&, const QString& path, QUrl& outUrl, QString&) {
        outUrl = QUrl(QStringLiteral("http://127.0.0.1:1%1").arg(path));
        return true;
    };
}

SageHourlySalesRequest hourlyRequest(const QDate& firstDate, const QDate& lastDate, const QDateTime& until)
{
    SageHourlySalesRequest request;
    request.m_mall = SageMall::Cafe24;
    request.m_firstDate = firstDate;
    request.m_lastDate = lastDate;
    request.m_until = until;
    return request;
}

std::function<bool()> notCanceled()
{
    return []() { return false; };
}

QByteArray ordersRequestLine(const QByteArray& startDate, const QByteArray& endDate, int offset)
{
    return QByteArray("GET /api/v2/admin/orders?date_type=pay_date&start_date=") + startDate + "&end_date=" + endDate +
           "&embed=items&limit=1000&offset=" + QByteArray::number(offset) + " HTTP/1.1";
}

QList<QByteArray> requestLines(const SageTestServedRequests& served)
{
    QList<QByteArray> lines;
    for (const QByteArray& request : served.m_requests) {
        lines.append(request.left(request.indexOf("\r\n")));
    }
    return lines;
}

QByteArray bearerHeader(const QByteArray& accessToken)
{
    return QByteArray("\r\nAuthorization: Bearer ") + accessToken + "\r\n";
}

}

class SageCafe24MallSalesSourceTest : public QObject
{
    Q_OBJECT

private slots:
    void addOrdersSumsItemsOfDocsShapedOrder();
    void addOrdersSubtractsShippingFeeDiscounts_data();
    void addOrdersSubtractsShippingFeeDiscounts();
    void addOrdersFailsWhenShippingFeeIsBelowZero();
    void addOrdersAddsShippingFeeOfOrderWithoutItems();
    void addOrdersCountsOnlySelfMarketOrders();
    void addOrdersDeductsOnlyCompletedClaims_data();
    void addOrdersDeductsOnlyCompletedClaims();
    void addOrdersFailsWhenClaimQuantityExceedsQuantity();
    void addOrdersCountsOrderOnce();
    void addOrdersPutsOrderInKstPaymentHour();
    void addOrdersSkipsPaymentDateOutsideRequestedDays();
    void addOrdersSkipsPaymentDateAfterUntil();
    void addOrdersFailsWhenPaymentDateCannotBeRead_data();
    void addOrdersFailsWhenPaymentDateCannotBeRead();
    void addOrdersFailsWhenAmountCannotBeRead_data();
    void addOrdersFailsWhenAmountCannotBeRead();
    void addOrdersFailsWhenQuantityCannotBeRead_data();
    void addOrdersFailsWhenQuantityCannotBeRead();
    void addOrdersFailsWhenOrderValueCannotBeRead_data();
    void addOrdersFailsWhenOrderValueCannotBeRead();
    void addOrdersFailsWhenItemsIsNotArray_data();
    void addOrdersFailsWhenItemsIsNotArray();
    void addOrdersFailsWhenOrdersIsMissing_data();
    void addOrdersFailsWhenOrdersIsMissing();
    void addOrdersAcceptsEmptyOrders();
    void addOrdersReportsReceivedOrderCount();
    void ordersQueryAsksPaymentDateRangeItemsAndPage();
    void paymentDateRangesSplitIntoThirtyOneDays();
    void paymentDateRangesAreEmptyWhenLastIsBeforeFirst();
    void fetchHourlySalesFailsWithoutKeys();
    void fetchHourlySalesFailsWithoutUntil();
    void fetchHourlySalesReturnsEmptyDayWithoutRequestRightAfterMidnight();
    void fetchHourlySalesRequestsOffsetPagesUntilShortPage();
    void fetchHourlySalesSplitsLongRangeIntoPaymentDateRanges();
    void fetchHourlySalesRenewsRejectedReusedTokenOnce();
    void fetchHourlySalesReportsHttpFailure_data();
    void fetchHourlySalesReportsHttpFailure();
    void fetchHourlySalesEndsWhenCanceled();
    void fetchHourlySalesFailsWhenOffsetPassesLimit();
};

void SageCafe24MallSalesSourceTest::addOrdersSumsItemsOfDocsShapedOrder()
{
    const QByteArray body = ordersPage({order(
        SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:21:35+09:00"),
        {paidItem(QStringLiteral("29000.00")), orderItem(QStringLiteral("15000.50"), 2, QStringLiteral("N40"), 0)})});
    QSet<QString> seenOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QString error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, testUntil(), seenOrderIds, days, orderCount, error),
             qPrintable(error));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(10);
    QCOMPARE(bin.m_productOrders, 2.0);
    QCOMPARE(bin.m_paidProductAmount, 44000.5);
    QCOMPARE(bin.m_refundedProductAmount, 0.0);
    QCOMPARE(bin.m_refundedProductOrders, 0.0);
    QCOMPARE(bin.m_shippingFee, 2500.0);
    QCOMPARE(bin.m_visitors, 0.0);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 2.0);
    QCOMPARE(orderCount, 1);
    QVERIFY(seenOrderIds.contains(SAGE_TEST_ORDER_ID));
}

void SageCafe24MallSalesSourceTest::addOrdersSubtractsShippingFeeDiscounts_data()
{
    QTest::addColumn<QString>("shippingFee");
    QTest::addColumn<QString>("shippingFeeDiscount");
    QTest::addColumn<QString>("couponShippingFee");
    QTest::addColumn<double>("expectedShippingFee");

    QTest::newRow("no discount") << QStringLiteral("2500.00") << QStringLiteral("0.00") << QStringLiteral("0.00")
                                 << 2500.0;
    QTest::newRow("both discounts") << QStringLiteral("5000.00") << QStringLiteral("1000.00")
                                    << QStringLiteral("500.00") << 3500.0;
    QTest::newRow("free shipping") << QStringLiteral("2500.00") << QStringLiteral("2500.00") << QStringLiteral("0.00")
                                   << 0.0;
}

void SageCafe24MallSalesSourceTest::addOrdersSubtractsShippingFeeDiscounts()
{
    QFETCH(QString, shippingFee);
    QFETCH(QString, shippingFeeDiscount);
    QFETCH(QString, couponShippingFee);
    QFETCH(double, expectedShippingFee);
    const QJsonObject discountedOrder = withValue(
        paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T11:00:00+09:00"), QStringLiteral("9000.00")),
        QStringLiteral("initial_order_amount"), orderAmount(shippingFee, shippingFeeDiscount, couponShippingFee));
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY2(addOrdersOfDay(ordersPage({discountedOrder}), days, error), qPrintable(error));

    QCOMPARE(days.at(0).m_hourBins.at(11).m_shippingFee, expectedShippingFee);
    QCOMPARE(days.at(0).m_hourBins.at(11).m_paidProductAmount, 9000.0);
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenShippingFeeIsBelowZero()
{
    const QJsonObject discountedOrder =
        withValue(paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T11:00:00+09:00"), QStringLiteral("9000.00")),
                  QStringLiteral("initial_order_amount"),
                  orderAmount(QStringLiteral("2500.00"), QStringLiteral("2500.00"), QStringLiteral("500.00")));
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY(!addOrdersOfDay(ordersPage({discountedOrder}), days, error));

    QCOMPARE(error, QStringLiteral(
                        "CAFE24 주문의 배송비에서 할인을 뺀 값이 0보다 작습니다. Key=initial_order_amount Value=-500"));
    QCOMPARE(daySum(days.at(0)).m_productOrders, 0.0);
}

void SageCafe24MallSalesSourceTest::addOrdersAddsShippingFeeOfOrderWithoutItems()
{
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T12:00:00+09:00"), {})}),
                            days, error),
             qPrintable(error));

    QCOMPARE(days.at(0).m_hourBins.at(12).m_productOrders, 0.0);
    QCOMPARE(days.at(0).m_hourBins.at(12).m_shippingFee, 2500.0);
}

void SageCafe24MallSalesSourceTest::addOrdersCountsOnlySelfMarketOrders()
{
    const QJsonObject naverPayOrder =
        withValue(paidOrder(QStringLiteral("20261020-0000001"), QStringLiteral("2026-10-20T09:00:00+09:00"),
                            QStringLiteral("10000.00")),
                  QStringLiteral("order_place_id"), QStringLiteral("NCHECKOUT"));
    const QJsonObject marketOrder =
        withValue(paidOrder(QStringLiteral("20261020-0000002"), QStringLiteral("2026-10-20T09:10:00+09:00"),
                            QStringLiteral("20000.00")),
                  QStringLiteral("market_id"), QStringLiteral("coupang"));
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY2(addOrdersOfDay(ordersPage({naverPayOrder, marketOrder}), days, error), qPrintable(error));

    QCOMPARE(days.at(0).m_hourBins.at(9).m_productOrders, 1.0);
    QCOMPARE(days.at(0).m_hourBins.at(9).m_paidProductAmount, 10000.0);
    QCOMPARE(days.at(0).m_hourBins.at(9).m_shippingFee, 2500.0);
}

void SageCafe24MallSalesSourceTest::addOrdersDeductsOnlyCompletedClaims_data()
{
    QTest::addColumn<QString>("orderStatus");
    QTest::addColumn<int>("claimQuantity");
    QTest::addColumn<double>("refundedProductAmount");
    QTest::addColumn<double>("refundedProductOrders");

    QTest::newRow("cancel completed whole") << QStringLiteral("C40") << 3 << 30000.0 << 1.0;
    QTest::newRow("cancel completed before refund") << QStringLiteral("C41") << 3 << 30000.0 << 1.0;
    QTest::newRow("cancel completed refund requested partial") << QStringLiteral("C42") << 1 << 10000.0 << 0.0;
    QTest::newRow("cancel completed refund held partial") << QStringLiteral("C43") << 2 << 20000.0 << 0.0;
    QTest::newRow("return completed whole") << QStringLiteral("R40") << 3 << 30000.0 << 1.0;
    QTest::newRow("return completed before refund partial") << QStringLiteral("R41") << 1 << 10000.0 << 0.0;
    QTest::newRow("return completed refund requested whole") << QStringLiteral("R42") << 3 << 30000.0 << 1.0;
    QTest::newRow("return completed refund held partial") << QStringLiteral("R43") << 2 << 20000.0 << 0.0;
    QTest::newRow("cancel requested") << QStringLiteral("C00") << 3 << 0.0 << 0.0;
    QTest::newRow("canceled before deposit") << QStringLiteral("C47") << 3 << 0.0 << 0.0;
    QTest::newRow("return requested") << QStringLiteral("R00") << 3 << 0.0 << 0.0;
    QTest::newRow("delivered") << QStringLiteral("N40") << 0 << 0.0 << 0.0;
}

void SageCafe24MallSalesSourceTest::addOrdersDeductsOnlyCompletedClaims()
{
    QFETCH(QString, orderStatus);
    QFETCH(int, claimQuantity);
    QFETCH(double, refundedProductAmount);
    QFETCH(double, refundedProductOrders);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {orderItem(QStringLiteral("30000.00"), 3, orderStatus, claimQuantity)})}),
                            days, error),
             qPrintable(error));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(13);
    QCOMPARE(bin.m_productOrders, 1.0);
    QCOMPARE(bin.m_paidProductAmount, 30000.0);
    QCOMPARE(bin.m_refundedProductAmount, refundedProductAmount);
    QCOMPARE(bin.m_refundedProductOrders, refundedProductOrders);
    QCOMPARE(bin.m_shippingFee, 2500.0);
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenClaimQuantityExceedsQuantity()
{
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY(!addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {orderItem(QStringLiteral("30000.00"), 3, QStringLiteral("C40"), 4)})}),
                            days, error));

    QCOMPARE(error, QStringLiteral(
                        "CAFE24 품주의 클레임 수량이 주문 수량보다 많습니다. Key=claim_quantity Value=4 quantity=3"));
}

void SageCafe24MallSalesSourceTest::addOrdersCountsOrderOnce()
{
    const QByteArray body = ordersPage(
        {paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T14:00:00+09:00"), QStringLiteral("10000.00")),
         paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T14:00:00+09:00"), QStringLiteral("10000.00")),
         paidOrder(QStringLiteral("20261020-0000002"), QStringLiteral("2026-10-20T14:05:00+09:00"),
                   QStringLiteral("7000.00")),
         paidOrder(QStringLiteral("20261020-0000003"), QStringLiteral("2026-10-20T14:10:00+09:00"),
                   QStringLiteral("5000.00"))});
    QSet<QString> seenOrderIds{QStringLiteral("20261020-0000003")};
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QString error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, testUntil(), seenOrderIds, days, orderCount, error),
             qPrintable(error));

    QCOMPARE(days.at(0).m_hourBins.at(14).m_productOrders, 2.0);
    QCOMPARE(days.at(0).m_hourBins.at(14).m_paidProductAmount, 17000.0);
    QCOMPARE(days.at(0).m_hourBins.at(14).m_shippingFee, 5000.0);
    QCOMPARE(seenOrderIds, QSet<QString>({SAGE_TEST_ORDER_ID, QStringLiteral("20261020-0000002"),
                                          QStringLiteral("20261020-0000003")}));
    QCOMPARE(orderCount, 4);
}

void SageCafe24MallSalesSourceTest::addOrdersPutsOrderInKstPaymentHour()
{
    const QByteArray body = ordersPage(
        {paidOrder(QStringLiteral("1"), QStringLiteral("2026-10-19T15:30:00Z"), QStringLiteral("1000.00")),
         paidOrder(QStringLiteral("2"), QStringLiteral("2026-10-20T00:00:00+09:00"), QStringLiteral("2000.00")),
         paidOrder(QStringLiteral("3"), QStringLiteral("2026-10-19T23:59:59+09:00"), QStringLiteral("3000.00")),
         paidOrder(QStringLiteral("4"), QStringLiteral("2026-10-20T23:59:59.999+09:00"), QStringLiteral("4000.00"))});
    QSet<QString> seenOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 19), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QString error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, pastUntil(), seenOrderIds, days, orderCount, error),
             qPrintable(error));

    QCOMPARE(days.at(1).m_hourBins.at(0).m_paidProductAmount, 3000.0);
    QCOMPARE(days.at(0).m_hourBins.at(23).m_paidProductAmount, 3000.0);
    QCOMPARE(days.at(1).m_hourBins.at(23).m_paidProductAmount, 4000.0);
    QCOMPARE(days.at(1).m_hourBins.at(0).m_productOrders, 2.0);
}

void SageCafe24MallSalesSourceTest::addOrdersSkipsPaymentDateOutsideRequestedDays()
{
    const QByteArray body = ordersPage(
        {paidOrder(QStringLiteral("1"), QStringLiteral("2026-10-19T23:59:59+09:00"), QStringLiteral("1000.00")),
         paidOrder(QStringLiteral("2"), QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("2000.00")),
         paidOrder(QStringLiteral("3"), QStringLiteral("2026-10-21T00:00:00+09:00"), QStringLiteral("3000.00"))});
    QSet<QString> seenOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QString error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, pastUntil(), seenOrderIds, days, orderCount, error),
             qPrintable(error));

    QCOMPARE(days.size(), 1);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 1.0);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, 2000.0);
    QCOMPARE(seenOrderIds, QSet<QString>({QStringLiteral("2")}));
}

void SageCafe24MallSalesSourceTest::addOrdersSkipsPaymentDateAfterUntil()
{
    const QByteArray body = ordersPage(
        {paidOrder(QStringLiteral("1"), QStringLiteral("2026-10-19T23:00:00+09:00"), QStringLiteral("1000.00")),
         paidOrder(QStringLiteral("2"), QStringLiteral("2026-10-20T14:32:05+09:00"), QStringLiteral("2000.00")),
         paidOrder(QStringLiteral("3"), QStringLiteral("2026-10-20T14:32:06+09:00"), QStringLiteral("3000.00"))});
    QSet<QString> seenOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 19), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QString error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, testUntil(), seenOrderIds, days, orderCount, error),
             qPrintable(error));

    QCOMPARE(days.at(0).m_hourBins.at(23).m_paidProductAmount, 1000.0);
    QCOMPARE(days.at(1).m_hourBins.at(14).m_paidProductAmount, 2000.0);
    QCOMPARE(daySum(days.at(1)).m_productOrders, 1.0);
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenPaymentDateCannotBeRead_data()
{
    QTest::addColumn<QJsonValue>("paymentDate");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("no offset") << QJsonValue(QStringLiteral("2026-10-20T10:00:00"))
                               << QStringLiteral("2026-10-20T10:00:00");
    QTest::newRow("date only") << QJsonValue(QStringLiteral("2026-10-20")) << QStringLiteral("2026-10-20");
    QTest::newRow("not a time") << QJsonValue(QStringLiteral("yesterday")) << QStringLiteral("yesterday");
    QTest::newRow("missing") << QJsonValue(QJsonValue::Undefined) << QString();
    QTest::newRow("null") << QJsonValue(QJsonValue::Null) << QString();
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenPaymentDateCannotBeRead()
{
    QFETCH(QJsonValue, paymentDate);
    QFETCH(QString, shownValue);
    const QJsonObject unreadableOrder =
        withValue(paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("1000.00")),
                  QStringLiteral("payment_date"), paymentDate);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY(!addOrdersOfDay(ordersPage({unreadableOrder}), days, error));

    QCOMPARE(error, QStringLiteral("CAFE24 주문의 결제 시각을 읽을 수 없습니다. Value=%1").arg(shownValue));
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenAmountCannotBeRead_data()
{
    QTest::addColumn<QString>("target");
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("shownKey");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("item payment amount number")
        << QStringLiteral("item") << QStringLiteral("payment_amount") << QJsonValue(29000)
        << QStringLiteral("payment_amount") << QStringLiteral("29000");
    QTest::newRow("item payment amount with comma")
        << QStringLiteral("item") << QStringLiteral("payment_amount") << QJsonValue(QStringLiteral("29,000.00"))
        << QStringLiteral("payment_amount") << QStringLiteral("29,000.00");
    QTest::newRow("item payment amount missing")
        << QStringLiteral("item") << QStringLiteral("payment_amount") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral("payment_amount") << QString();
    QTest::newRow("initial order amount missing")
        << QStringLiteral("order") << QStringLiteral("initial_order_amount") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral("initial_order_amount") << QString();
    QTest::newRow("initial order amount null")
        << QStringLiteral("order") << QStringLiteral("initial_order_amount") << QJsonValue(QJsonValue::Null)
        << QStringLiteral("initial_order_amount") << QString();
    QTest::newRow("shipping fee missing")
        << QStringLiteral("initial amount") << QStringLiteral("shipping_fee") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral("initial_order_amount.shipping_fee") << QString();
    QTest::newRow("shipping fee discount null")
        << QStringLiteral("initial amount") << QStringLiteral("shipping_fee_discount_amount")
        << QJsonValue(QJsonValue::Null) << QStringLiteral("initial_order_amount.shipping_fee_discount_amount")
        << QString();
    QTest::newRow("coupon shipping fee text")
        << QStringLiteral("initial amount") << QStringLiteral("coupon_shipping_fee_amount")
        << QJsonValue(QStringLiteral("free")) << QStringLiteral("initial_order_amount.coupon_shipping_fee_amount")
        << QStringLiteral("free");
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenAmountCannotBeRead()
{
    QFETCH(QString, target);
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(QString, shownKey);
    QFETCH(QString, shownValue);
    const QJsonObject item = target == QStringLiteral("item")
                                 ? withValue(paidItem(QStringLiteral("29000.00")), key, value)
                                 : paidItem(QStringLiteral("29000.00"));
    QJsonObject unreadableOrder = order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), {item});
    if (target == QStringLiteral("order")) {
        unreadableOrder = withValue(unreadableOrder, key, value);
    }
    if (target == QStringLiteral("initial amount")) {
        unreadableOrder =
            withValue(unreadableOrder, QStringLiteral("initial_order_amount"),
                      withValue(orderAmount(QStringLiteral("2500.00"), QStringLiteral("0.00"), QStringLiteral("0.00")),
                                key, value));
    }
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY(!addOrdersOfDay(ordersPage({unreadableOrder}), days, error));

    QCOMPARE(error, QStringLiteral("CAFE24 주문의 금액을 읽을 수 없습니다. Key=%1 Value=%2").arg(shownKey, shownValue));
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenQuantityCannotBeRead_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("quantity zero") << QStringLiteral("quantity") << QJsonValue(0) << QStringLiteral("0");
    QTest::newRow("quantity text") << QStringLiteral("quantity") << QJsonValue(QStringLiteral("1"))
                                   << QStringLiteral("1");
    QTest::newRow("quantity missing") << QStringLiteral("quantity") << QJsonValue(QJsonValue::Undefined) << QString();
    QTest::newRow("claim quantity negative")
        << QStringLiteral("claim_quantity") << QJsonValue(-1) << QStringLiteral("-1");
    QTest::newRow("claim quantity missing")
        << QStringLiteral("claim_quantity") << QJsonValue(QJsonValue::Undefined) << QString();
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenQuantityCannotBeRead()
{
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(QString, shownValue);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY(!addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"),
                                              {withValue(paidItem(QStringLiteral("29000.00")), key, value)})}),
                            days, error));

    QCOMPARE(error, QStringLiteral("CAFE24 품주의 수량을 읽을 수 없습니다. Key=%1 Value=%2").arg(key, shownValue));
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenOrderValueCannotBeRead_data()
{
    QTest::addColumn<bool>("isItemValue");
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("market id missing") << false << QStringLiteral("market_id") << QJsonValue(QJsonValue::Undefined)
                                       << QString();
    QTest::newRow("market id null") << false << QStringLiteral("market_id") << QJsonValue(QJsonValue::Null)
                                    << QString();
    QTest::newRow("market id empty") << false << QStringLiteral("market_id") << QJsonValue(QString()) << QString();
    QTest::newRow("order id missing") << false << QStringLiteral("order_id") << QJsonValue(QJsonValue::Undefined)
                                      << QString();
    QTest::newRow("order id number") << false << QStringLiteral("order_id") << QJsonValue(123) << QStringLiteral("123");
    QTest::newRow("order status missing")
        << true << QStringLiteral("order_status") << QJsonValue(QJsonValue::Undefined) << QString();
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenOrderValueCannotBeRead()
{
    QFETCH(bool, isItemValue);
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(QString, shownValue);
    const QJsonObject item = isItemValue ? withValue(paidItem(QStringLiteral("29000.00")), key, value)
                                         : paidItem(QStringLiteral("29000.00"));
    const QJsonObject paid = order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), {item});
    QSet<QString> seenOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QString error;

    QVERIFY(!SageCafe24MallSalesSource::addOrders(ordersPage({isItemValue ? paid : withValue(paid, key, value)}),
                                                  testUntil(), seenOrderIds, days, orderCount, error));

    QCOMPARE(error, QStringLiteral("CAFE24 주문 값을 읽을 수 없습니다. Key=%1 Value=%2").arg(key, shownValue));
    QVERIFY(seenOrderIds.isEmpty());
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenItemsIsNotArray_data()
{
    QTest::addColumn<QJsonValue>("items");

    QTest::newRow("missing") << QJsonValue(QJsonValue::Undefined);
    QTest::newRow("null") << QJsonValue(QJsonValue::Null);
    QTest::newRow("object") << QJsonValue(QJsonObject{});
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenItemsIsNotArray()
{
    QFETCH(QJsonValue, items);
    const QJsonObject itemlessOrder =
        withValue(paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("1000.00")),
                  QStringLiteral("items"), items);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY(!addOrdersOfDay(ordersPage({itemlessOrder}), days, error));

    QCOMPARE(error, QStringLiteral("CAFE24 주문의 품주 목록을 읽을 수 없습니다. OrderId=20261020-0000001"));
    QCOMPARE(daySum(days.at(0)).m_shippingFee, 0.0);
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenOrdersIsMissing_data()
{
    QTest::addColumn<QByteArray>("body");

    QTest::newRow("not json") << QByteArray("<html>busy</html>");
    QTest::newRow("orders missing") << QByteArray("{\"count\":0}");
    QTest::newRow("orders object") << QByteArray("{\"orders\":{}}");
    QTest::newRow("json array") << QByteArray("[{\"orders\":[]}]");
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenOrdersIsMissing()
{
    QFETCH(QByteArray, body);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString error;

    QVERIFY(!addOrdersOfDay(body, days, error));

    QCOMPARE(error, QStringLiteral("CAFE24 주문 응답을 읽을 수 없습니다. Body=%1").arg(QString::fromUtf8(body)));
}

void SageCafe24MallSalesSourceTest::addOrdersAcceptsEmptyOrders()
{
    QSet<QString> seenOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 7;
    QString error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(QByteArray("{\"orders\":[]}"), testUntil(), seenOrderIds, days,
                                                  orderCount, error),
             qPrintable(error));

    QCOMPARE(orderCount, 0);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 0.0);
    QCOMPARE(days.at(0).m_hourBins.size(), 24);
}

void SageCafe24MallSalesSourceTest::addOrdersReportsReceivedOrderCount()
{
    const QByteArray body = ordersPage(
        {paidOrder(QStringLiteral("1"), QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("1000.00")),
         withValue(
             paidOrder(QStringLiteral("2"), QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("1000.00")),
             QStringLiteral("market_id"), QStringLiteral("naver")),
         paidOrder(QStringLiteral("3"), QStringLiteral("2026-10-21T10:00:00+09:00"), QStringLiteral("1000.00"))});
    QSet<QString> seenOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QString error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, pastUntil(), seenOrderIds, days, orderCount, error),
             qPrintable(error));

    QCOMPARE(orderCount, 3);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 1.0);
}

void SageCafe24MallSalesSourceTest::ordersQueryAsksPaymentDateRangeItemsAndPage()
{
    QCOMPARE(SageCafe24MallSalesSource::ordersQuery({QDate(2026, 10, 1), QDate(2026, 10, 31)}, 2000),
             QStringLiteral("date_type=pay_date&start_date=2026-10-01&end_date=2026-10-31&embed=items"
                            "&limit=1000&offset=2000"));
}

void SageCafe24MallSalesSourceTest::paymentDateRangesSplitIntoThirtyOneDays()
{
    const QList<SageCafe24PaymentDateRange> ranges =
        SageCafe24MallSalesSource::paymentDateRanges(QDate(2026, 1, 1), QDate(2026, 3, 5));

    QCOMPARE(ranges.size(), 3);
    QCOMPARE(ranges.at(0).m_from, QDate(2026, 1, 1));
    QCOMPARE(ranges.at(0).m_to, QDate(2026, 1, 31));
    QCOMPARE(ranges.at(1).m_from, QDate(2026, 2, 1));
    QCOMPARE(ranges.at(1).m_to, QDate(2026, 3, 3));
    QCOMPARE(ranges.at(2).m_from, QDate(2026, 3, 4));
    QCOMPARE(ranges.at(2).m_to, QDate(2026, 3, 5));
    for (const SageCafe24PaymentDateRange& range : ranges) {
        QVERIFY(range.m_from.daysTo(range.m_to) < 31);
    }
}

void SageCafe24MallSalesSourceTest::paymentDateRangesAreEmptyWhenLastIsBeforeFirst()
{
    QVERIFY(SageCafe24MallSalesSource::paymentDateRanges(QDate(2026, 10, 20), QDate(2026, 10, 19)).isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesFailsWithoutKeys()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(unusedApiUrl(), limiter, settings);
    const SageCafe24MallSalesSource source(unusedApiUrl(), limiter, tokenSource);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(error, QStringLiteral("연동 정보가 없는 쇼핑몰입니다. Mall=cafe24"));
    QVERIFY(days.isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesFailsWithoutUntil()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(unusedApiUrl(), limiter, settings);
    const SageCafe24MallSalesSource source(unusedApiUrl(), limiter, tokenSource);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), QDateTime()),
                                     notCanceled(), days, error));

    QCOMPARE(error, QStringLiteral("받을 끝 시각이 없습니다. Mall=cafe24"));
    QVERIFY(days.isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesReturnsEmptyDayWithoutRequestRightAfterMidnight()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(unusedApiUrl(), limiter, settings);
    const SageCafe24MallSalesSource source(unusedApiUrl(), limiter, tokenSource);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20),
                                                   kstDateTime(QDate(2026, 10, 19), QTime(23, 59, 55))),
                                     notCanceled(), days, error),
             qPrintable(error));

    QCOMPARE(days.size(), 1);
    QCOMPARE(days.at(0).m_date, QDate(2026, 10, 20));
    QCOMPARE(days.at(0).m_hourBins.size(), 24);
    QVERIFY(!days.at(0).m_isVisitorsProvided);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 0.0);
    QCOMPARE(settings.credential(SageMall::Cafe24, SAGE_MALL_KEY_REFRESH_TOKEN).value_or(QString()),
             QStringLiteral("refresh-1"));
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesRequestsOffsetPagesUntilShortPage()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")),
                    okResponse(generatedOrdersPage(1, 1000, QStringLiteral("2026-10-20T10:20:30+09:00"))),
                    okResponse(generatedOrdersPage(1001, 999, QStringLiteral("2026-10-20T13:05:00+09:00")))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageCafe24MallSalesSource source(localApiUrl(server), limiter, tokenSource);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(error));

    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 0),
                                ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 1000)}));
    QVERIFY2(served.m_requests.at(1).contains(bearerHeader(QByteArray("access-1"))),
             served.m_requests.at(1).constData());
    QVERIFY2(served.m_requests.at(2).contains(bearerHeader(QByteArray("access-1"))),
             served.m_requests.at(2).constData());
    QCOMPARE(settings.credential(SageMall::Cafe24, SAGE_MALL_KEY_REFRESH_TOKEN).value_or(QString()),
             QStringLiteral("refresh-2"));
    QCOMPARE(days.size(), 1);
    QCOMPARE(days.at(0).m_date, QDate(2026, 10, 20));
    QCOMPARE(days.at(0).m_hourBins.size(), 24);
    QVERIFY(!days.at(0).m_isVisitorsProvided);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_productOrders, 1000.0);
    QCOMPARE(days.at(0).m_hourBins.at(13).m_productOrders, 999.0);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 1999000.0);
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesSplitsLongRangeIntoPaymentDateRanges()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), okResponse(ordersPage({}))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageCafe24MallSalesSource source(localApiUrl(server), limiter, tokenSource);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 9, 1), QDate(2026, 10, 5), pastUntil()), notCanceled(),
                                     days, error),
             qPrintable(error));

    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                ordersRequestLine(QByteArray("2026-09-01"), QByteArray("2026-10-01"), 0),
                                ordersRequestLine(QByteArray("2026-10-02"), QByteArray("2026-10-05"), 0)}));
    QCOMPARE(days.size(), 35);
    QCOMPARE(days.constFirst().m_date, QDate(2026, 9, 1));
    QCOMPARE(days.constLast().m_date, QDate(2026, 10, 5));
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesRenewsRejectedReusedTokenOnce()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), okResponse(ordersPage({})),
                    unauthorizedResponse(), tokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3")),
                    okResponse(ordersPage({paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"),
                                                     QStringLiteral("8000.00"))}))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageCafe24MallSalesSource source(localApiUrl(server), limiter, tokenSource);
    QList<SageSalesDayDto> firstDays;
    QList<SageSalesDayDto> secondDays;
    QString error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 19), QDate(2026, 10, 19), testUntil()),
                                     notCanceled(), firstDays, error),
             qPrintable(error));
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), secondDays, error),
             qPrintable(error));

    const QByteArray secondDayRequestLine = ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 0);
    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                ordersRequestLine(QByteArray("2026-10-19"), QByteArray("2026-10-19"), 0),
                                secondDayRequestLine, SAGE_TEST_TOKEN_REQUEST_LINE, secondDayRequestLine}));
    QVERIFY2(served.m_requests.at(2).contains(bearerHeader(QByteArray("access-1"))),
             served.m_requests.at(2).constData());
    QVERIFY2(served.m_requests.at(3).contains(QByteArray("grant_type=refresh_token&refresh_token=refresh-2")),
             served.m_requests.at(3).constData());
    QVERIFY2(served.m_requests.at(4).contains(bearerHeader(QByteArray("access-2"))),
             served.m_requests.at(4).constData());
    QCOMPARE(settings.credential(SageMall::Cafe24, SAGE_MALL_KEY_REFRESH_TOKEN).value_or(QString()),
             QStringLiteral("refresh-3"));
    QCOMPARE(daySum(secondDays.at(0)).m_paidProductAmount, 8000.0);
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesReportsHttpFailure_data()
{
    QTest::addColumn<QByteArray>("response");
    QTest::addColumn<QString>("expectedError");

    QTest::newRow("unauthorized with new token")
        << unauthorizedResponse()
        << QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.\n\n서버 응답: "
                          "{\"error\":{\"code\":401,\"message\":\"Invalid access_token\"}}");
    QTest::newRow("server error") << httpResponse(QByteArray("500 Internal Server Error"), QByteArray("oops"))
                                  << QStringLiteral("연결 실패 (HTTP 500)\n\n서버 응답: oops");
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesReportsHttpFailure()
{
    QFETCH(QByteArray, response);
    QFETCH(QString, expectedError);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), response}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageCafe24MallSalesSource source(localApiUrl(server), limiter, tokenSource);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(error, expectedError);
    QCOMPARE(served.m_connectionCount, 2);
    QVERIFY(days.isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesEndsWhenCanceled()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")),
                    okResponse(generatedOrdersPage(1, 1000, QStringLiteral("2026-10-20T10:20:30+09:00")))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageCafe24MallSalesSource source(localApiUrl(server), limiter, tokenSource);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY(!source.fetchHourlySales(
        hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
        [&served]() { return served.m_connectionCount >= 2; }, days, error));

    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=cafe24"));
    QCOMPARE(served.m_connectionCount, 2);
    QVERIFY(days.isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesFailsWhenOffsetPassesLimit()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(
        server,
        {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), okResponse(otherDayOrdersPage(1000))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageCafe24MallSalesSource source(localApiUrl(server), limiter, tokenSource);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(error,
             QStringLiteral("CAFE24 주문이 너무 많아 한 조회 구간에서 다 받을 수 없습니다. Key=offset Value=16000"));
    QCOMPARE(served.m_connectionCount, 17);
    QCOMPARE(requestLines(served).constLast(),
             ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 15000));
    QVERIFY(days.isEmpty());
}

QTEST_GUILESS_MAIN(SageCafe24MallSalesSourceTest)
#include "SageCafe24MallSalesSourceTest.moc"
