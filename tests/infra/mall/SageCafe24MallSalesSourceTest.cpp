#include "infra/mall/SageCafe24MallSalesSource.h"

#include "SageTestMallFile.h"
#include "SageTestMallSales.h"
#include "SageTestMallServer.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/mall/SageCafe24AccessTokenSource.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageMallDataCheckLog.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QMap>
#include <QObject>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>
#include <QUrl>
#include <QtTypes>

#include <cmath>
#include <functional>
#include <optional>
#include <utility>

using SageTestMallFile::SAGE_TEST_READ_ONLY_PERMISSIONS;
using SageTestMallFile::SAGE_TEST_WRITE_PERMISSIONS;
using SageTestMallSales::causeThenDetail;
using SageTestMallSales::dataCheckLogLinesWithoutTime;
using SageTestMallSales::dataCheckNoteTexts;
using SageTestMallSales::kstDateTime;
using SageTestMallSales::notCanceled;
using SageTestMallSales::pastUntil;
using SageTestMallSales::requestedDays;
using SageTestMallSales::testUntil;
using SageTestMallSales::withValue;
using SageTestMallServer::httpResponse;
using SageTestMallServer::localAnalyticsApiUrl;
using SageTestMallServer::localApiUrl;
using SageTestMallServer::okResponse;
using SageTestMallServer::requestLines;
using SageTestMallServer::SAGE_TEST_UNUSED_HOST;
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
                       {QStringLiteral("app_item_discount_amount"), QStringLiteral("0.00")},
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
                       {QStringLiteral("order_place_id"), QStringLiteral("cafe24")},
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

bool addOrdersOfDay(const QByteArray& body, QList<SageSalesDayDto>& days,
                    QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& error)
{
    QSet<QString> seenOrderIds;
    QSet<QString> receivedOrderIds;
    qsizetype orderCount = 0;
    return SageCafe24MallSalesSource::addOrders(body, testUntil(), SageCafe24OrderPlaces{}, seenOrderIds,
                                                receivedOrderIds, days, orderCount, dataCheckNotes, error);
}

bool addOrdersOfDay(const QByteArray& body, QList<SageSalesDayDto>& days, SageMallFetchErrorDto& error)
{
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    return addOrdersOfDay(body, days, dataCheckNotes, error);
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
    SageMallFetchErrorDto error;
    return settings.saveCredentials(SageMall::Cafe24,
                                    {{SAGE_MALL_KEY_MALL_ID, QStringLiteral("myshop")},
                                     {SAGE_MALL_KEY_CLIENT_ID, QStringLiteral("client-1")},
                                     {SAGE_MALL_KEY_CLIENT_SECRET, QStringLiteral("secret-1")},
                                     {SAGE_MALL_KEY_REFRESH_TOKEN, QStringLiteral("refresh-1")}},
                                    error);
}

std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)> unusedApiUrl()
{
    return [](const QString&, const QString& path, QUrl& outUrl, QString&) {
        outUrl = QUrl(SAGE_TEST_UNUSED_HOST + path);
        return true;
    };
}

std::function<QUrl(const QString& path)> unusedAnalyticsApiUrl()
{
    return [](const QString& path) { return QUrl(SAGE_TEST_UNUSED_HOST + path); };
}

QJsonObject visitorItem(const QJsonValue& hour, const QJsonValue& visitCount)
{
    return QJsonObject{{QStringLiteral("first_visit_count"), 1},
                       {QStringLiteral("hour"), hour},
                       {QStringLiteral("re_visit_count"), 2},
                       {QStringLiteral("visit_count"), visitCount}};
}

QByteArray visitorsPage(const QList<QJsonObject>& items)
{
    QJsonArray itemArray;
    for (const QJsonObject& item : items) {
        itemArray.append(item);
    }
    return QJsonDocument(QJsonObject{{QStringLiteral("view"), itemArray}}).toJson(QJsonDocument::Compact);
}

bool addVisitorsOfDays(const QByteArray& body, QList<SageSalesDayDto>& days,
                       QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& error)
{
    return SageCafe24MallSalesSource::addVisitors(body, days.constFirst().m_date, days, dataCheckNotes, error);
}

bool addVisitorsOfDays(const QByteArray& body, QList<SageSalesDayDto>& days, SageMallFetchErrorDto& error)
{
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    return addVisitorsOfDays(body, days, dataCheckNotes, error);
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

QByteArray ordersRequestLine(const QByteArray& startDate, const QByteArray& endDate, int offset)
{
    return QByteArray("GET /api/v2/admin/orders?date_type=pay_date&start_date=") + startDate + "&end_date=" + endDate +
           "&embed=items&limit=1000&offset=" + QByteArray::number(offset) + " HTTP/1.1";
}

QByteArray visitorsRequestLine(const QByteArray& day)
{
    return QByteArray("GET /visitors/view?mall_id=myshop&shop_no=1&start_date=") + day + "&end_date=" + day +
           "&format_type=hour&device_type=total&limit=1000 HTTP/1.1";
}

QList<QByteArray> dayVisitorsRequestLines(const QDate& firstDate, const QDate& lastDate)
{
    QList<QByteArray> lines;
    for (QDate date = firstDate; date <= lastDate; date = date.addDays(1)) {
        const QByteArray day = date.toString(Qt::ISODate).toLatin1();
        lines.append(visitorsRequestLine(day));
    }
    return lines;
}

QByteArray forbiddenResponse()
{
    return httpResponse(QByteArray("403 Forbidden"),
                        QByteArray("{\"error\":{\"code\":403,\"message\":\"Insufficient scope\",\"more_info\":{}}}"));
}

QByteArray bearerHeader(const QByteArray& accessToken)
{
    return QByteArray("\r\nAuthorization: Bearer ") + accessToken + "\r\n";
}

QByteArray countResponse(int count)
{
    return okResponse(QByteArray("{\"count\":") + QByteArray::number(count) + "}");
}

QByteArray countRequestLine(const QByteArray& startDate, const QByteArray& endDate)
{
    return QByteArray("GET /api/v2/admin/orders/count?date_type=pay_date&start_date=") + startDate +
           "&end_date=" + endDate + " HTTP/1.1";
}

}

class SageCafe24MallSalesSourceTest : public QObject
{
    Q_OBJECT

private slots:
    void addOrdersSumsItemsOfDocsShapedOrder();
    void addOrdersComputesItemAmountWhenPaymentAmountIsEmpty_data();
    void addOrdersComputesItemAmountWhenPaymentAmountIsEmpty();
    void addOrdersTreatsEmptyOptionAndDiscountsAsZero();
    void addOrdersKeepsZeroPaymentAmountOfCanceledLine();
    void addOrdersKeepsComputedItemAmountBelowZero();
    void addOrdersFailsWhenNullPaymentAmountCannotBeComputed();
    void addOrdersSubtractsShippingFeeDiscounts_data();
    void addOrdersSubtractsShippingFeeDiscounts();
    void addOrdersKeepsShippingFeeBelowZero();
    void addOrdersSkipsOrderWithoutItems();
    void addOrdersSkipsCanceledBeforePaymentItemLines_data();
    void addOrdersSkipsCanceledBeforePaymentItemLines();
    void addOrdersCountsItemBeforePayment_data();
    void addOrdersCountsItemBeforePayment();
    void addOrdersKeepsShippingFeeWhenOneLineIsPaid();
    void addOrdersAcceptsEveryDocumentedStatusAfterPayment();
    void addOrdersCountsUnknownOrderStatus_data();
    void addOrdersCountsUnknownOrderStatus();
    void addOrdersFailsWhenOrderStatusCannotBeRead_data();
    void addOrdersFailsWhenOrderStatusCannotBeRead();
    void addOrdersDeductsNothingFromCompletedLineWithZeroClaim_data();
    void addOrdersDeductsNothingFromCompletedLineWithZeroClaim();
    void addOrdersKeepsNegativeAmount_data();
    void addOrdersKeepsNegativeAmount();
    void addOrdersFailsWhenRowIsNotObject_data();
    void addOrdersFailsWhenRowIsNotObject();
    void addOrdersAddsReceivedOrderIdsOfSkippedOrders();
    void addOrdersSkipsOrdersCountedBySmartStoreAndCoupang();
    void addOrdersFiltersOrderPlacesBySetting_data();
    void addOrdersFiltersOrderPlacesBySetting();
    void addOrdersSkipsExchangedItemLines();
    void addOrdersDeductsOnlyCompletedClaims_data();
    void addOrdersDeductsOnlyCompletedClaims();
    void addOrdersReadsEmptyClaimQuantityByStatus_data();
    void addOrdersReadsEmptyClaimQuantityByStatus();
    void addOrdersComputesClaimQuantityOverQuantityAsReceived();
    void addOrdersDeductsWholeCompletedLineWhenQuantityIsZero();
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
    void addOrdersKeepsQuantityOutOfRange_data();
    void addOrdersKeepsQuantityOutOfRange();
    void addOrdersFailsWhenOrderValueCannotBeRead_data();
    void addOrdersFailsWhenOrderValueCannotBeRead();
    void addOrdersFailsWhenItemsIsNotArray_data();
    void addOrdersFailsWhenItemsIsNotArray();
    void addOrdersFailsWhenOrdersIsMissing_data();
    void addOrdersFailsWhenOrdersIsMissing();
    void addOrdersAcceptsEmptyOrders();
    void addOrdersReportsReceivedOrderCount();
    void ordersQueryAsksPaymentDateRangeItemsAndPage();
    void ordersCountQueryAsksPaymentDateRange();
    void readOrdersCountReadsWholeCount();
    void readOrdersCountKeepsNegativeCount();
    void qStringToDoubleReadsNanAndInfinityAsNumbers_data();
    void qStringToDoubleReadsNanAndInfinityAsNumbers();
    void readOrdersCountFailsWhenCountCannotBeRead_data();
    void readOrdersCountFailsWhenCountCannotBeRead();
    void paymentDateRangesSplitIntoThirtyOneDays();
    void paymentDateRangesAreEmptyWhenLastIsBeforeFirst();
    void analyticsApiUrlIsHttpsAnalyticsHost();
    void visitorsQueryAsksOneDayByHour();
    void addVisitorsPutsVisitCountInDateHour();
    void addVisitorsReadsNumericStrings();
    void addVisitorsIgnoresDateOutsideDays();
    void addVisitorsFailsWhenValueCannotBeRead_data();
    void addVisitorsFailsWhenValueCannotBeRead();
    void addVisitorsAddsRepeatedHour();
    void addVisitorsSkipsHourOutsideDay_data();
    void addVisitorsSkipsHourOutsideDay();
    void addVisitorsKeepsNegativeVisitCount();
    void addVisitorsFailsWithoutSingleArrayKey_data();
    void addVisitorsFailsWithoutSingleArrayKey();
    void fetchHourlySalesFailsWithoutKeys();
    void fetchHourlySalesFailsWithoutUntil();
    void fetchHourlySalesReturnsEmptyDayWithoutRequestRightAfterMidnight();
    void fetchHourlySalesRequestsOffsetPagesUntilShortPage();
    void fetchHourlySalesFollowsOrderPlacesInSettingsFile_data();
    void fetchHourlySalesFollowsOrderPlacesInSettingsFile();
    void fetchHourlySalesSplitsLongRangeIntoPaymentDateRanges();
    void fetchHourlySalesRenewsRejectedReusedTokenOnce();
    void fetchHourlySalesReportsHttpFailure_data();
    void fetchHourlySalesReportsHttpFailure();
    void fetchHourlySalesEndsWhenCanceled();
    void fetchHourlySalesFailsWhenOffsetPassesLimit();
    void fetchHourlySalesAddsVisitorsAfterOrders();
    void fetchHourlySalesKeepsSalesWithoutVisitorsWhenVisitorsAreForbidden();
    void fetchHourlySalesKeepsSalesWithoutVisitorsWhenVisitorsFail_data();
    void fetchHourlySalesKeepsSalesWithoutVisitorsWhenVisitorsFail();
    void fetchHourlySalesKeepsReceivedOrdersWhenFewerThanCount();
    void fetchHourlySalesKeepsCompletedLineWithZeroClaimAndWritesDataCheckLog();
    void fetchHourlySalesSucceedsWhenDataCheckLogCannotBeWritten();
    void fetchHourlySalesMarksBadOrderValueInLongPageAsTooLongWithReceivedBodySize();
    void fetchHourlySalesAcceptsMoreOrdersThanCount();
    void fetchHourlySalesFailsWhenOrdersCountCannotBeRead();
    void fetchHourlySalesFailsWhenOrderPlaceSettingIsNotFlag();
    void fetchHourlySalesRenewsTokenRejectedByVisitorsOnce();
    void fetchHourlySalesEndsWhenCanceledBeforeSecondVisitorsDay();
    void fetchHourlySalesEndsWhenCanceledBeforeVisitors();
    void fetchHourlySalesKeepsSalesWithoutVisitorsWhenFirstVisitorsRangeIsForbidden();
    void fetchHourlySalesKeepsSalesWithoutVisitorsWhenVisitorsRejectNewToken();
    void fetchHourlySalesFailsWhenVisitorsTokenRenewalNeedsAttention_data();
    void fetchHourlySalesFailsWhenVisitorsTokenRenewalNeedsAttention();
    void fetchHourlySalesKeepsSalesWithoutVisitorsWhenVisitorsTokenRenewalFails();
    void visitorsCanBeProvided();
    void allRefundsCanBeDeducted();
};

void SageCafe24MallSalesSourceTest::addOrdersSumsItemsOfDocsShapedOrder()
{
    const QByteArray body = ordersPage({order(
        SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:21:35+09:00"),
        {paidItem(QStringLiteral("29000.00")), orderItem(QStringLiteral("15000.50"), 2, QStringLiteral("N40"), 0)})});
    QSet<QString> seenOrderIds;
    QSet<QString> receivedOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, testUntil(), SageCafe24OrderPlaces{}, seenOrderIds,
                                                  receivedOrderIds, days, orderCount, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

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

void SageCafe24MallSalesSourceTest::addOrdersComputesItemAmountWhenPaymentAmountIsEmpty_data()
{
    QTest::addColumn<QJsonValue>("paymentAmount");

    QTest::newRow("null") << QJsonValue(QJsonValue::Null);
    QTest::newRow("missing") << QJsonValue(QJsonValue::Undefined);
    QTest::newRow("empty string") << QJsonValue(QString());
}

void SageCafe24MallSalesSourceTest::addOrdersComputesItemAmountWhenPaymentAmountIsEmpty()
{
    QFETCH(QJsonValue, paymentAmount);
    QJsonObject item = orderItem(QStringLiteral("0.00"), 2, QStringLiteral("N40"), 0);
    item = withValue(item, QStringLiteral("payment_amount"), paymentAmount);
    item = withValue(item, QStringLiteral("option_price"), QStringLiteral("500.00"));
    item = withValue(item, QStringLiteral("coupon_discount_price"), QStringLiteral("2000.00"));
    item = withValue(item, QStringLiteral("app_item_discount_amount"), QStringLiteral("300.00"));
    const QByteArray body = ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:21:35+09:00"),
                                              {paidItem(QStringLiteral("29000.00")), item})});
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(body, days, error), qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(10);
    QCOMPARE(bin.m_productOrders, 2.0);
    QCOMPARE(bin.m_paidProductAmount, 29000.0 + (30000.0 + 500.0) * 2.0 - 1000.0 - 2000.0 - 300.0);
}

void SageCafe24MallSalesSourceTest::addOrdersTreatsEmptyOptionAndDiscountsAsZero()
{
    QJsonObject item = orderItem(QStringLiteral("0.00"), 2, QStringLiteral("N40"), 0);
    item = withValue(item, QStringLiteral("payment_amount"), QJsonValue(QJsonValue::Null));
    item = withValue(item, QStringLiteral("app_item_discount_amount"), QJsonValue(QJsonValue::Null));
    item = withValue(item, QStringLiteral("option_price"), QString());
    item = withValue(item, QStringLiteral("coupon_discount_price"), QJsonValue(QJsonValue::Undefined));
    const QByteArray body =
        ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:21:35+09:00"), {item})});
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(body, days, error), qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, 30000.0 * 2.0 - 1000.0);
}

void SageCafe24MallSalesSourceTest::addOrdersKeepsZeroPaymentAmountOfCanceledLine()
{
    const QJsonObject item = withValue(orderItem(QStringLiteral("0.00"), 2, QStringLiteral("C40"), 0),
                                       QStringLiteral("claim_quantity"), QJsonValue(QJsonValue::Null));
    const QByteArray body =
        ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), {item})});
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(body, days, error), qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(10);
    QCOMPARE(bin.m_productOrders, 1.0);
    QCOMPARE(bin.m_paidProductAmount, 0.0);
    QCOMPARE(bin.m_refundedProductAmount, 0.0);
    QCOMPARE(bin.m_refundedProductOrders, 1.0);
}

void SageCafe24MallSalesSourceTest::addOrdersKeepsComputedItemAmountBelowZero()
{
    QJsonObject item =
        withValue(paidItem(QStringLiteral("0.00")), QStringLiteral("payment_amount"), QJsonValue(QJsonValue::Null));
    item = withValue(item, QStringLiteral("coupon_discount_price"), QStringLiteral("40000.00"));
    const QByteArray body =
        ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), {item})});
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(body, days, dataCheckNotes, error), qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(10).m_productOrders, 1.0);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, -11000.0);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral("OrderId=20261020-0000001 ItemCode=20261020-0000001-01 | 판매가에서 할인을 "
                                         "뺀 값이 0보다 작음 — 계산한 값 그대로 | payment_amount=-11000")}));
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenNullPaymentAmountCannotBeComputed()
{
    QJsonObject item =
        withValue(paidItem(QStringLiteral("0.00")), QStringLiteral("payment_amount"), QJsonValue(QJsonValue::Null));
    item = withValue(item, QStringLiteral("product_price"), QJsonValue(QJsonValue::Null));
    const QByteArray body =
        ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), {item})});
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY(!addOrdersOfDay(body, days, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("CAFE24 주문의 금액을 읽을 수 없습니다. Key=product_price Value= (null)"
                            " OrderId=20261020-0000001 ItemCode=20261020-0000001-01"));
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
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({discountedOrder}), days, error), qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(11).m_shippingFee, expectedShippingFee);
    QCOMPARE(days.at(0).m_hourBins.at(11).m_paidProductAmount, 9000.0);
}

void SageCafe24MallSalesSourceTest::addOrdersKeepsShippingFeeBelowZero()
{
    const QJsonObject discountedOrder =
        withValue(paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T11:00:00+09:00"), QStringLiteral("9000.00")),
                  QStringLiteral("initial_order_amount"),
                  orderAmount(QStringLiteral("2500.00"), QStringLiteral("2500.00"), QStringLiteral("500.00")));
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({discountedOrder}), days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(11).m_shippingFee, -500.0);
    QCOMPARE(days.at(0).m_hourBins.at(11).m_paidProductAmount, 9000.0);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral("OrderId=20261020-0000001 | 배송비에서 할인을 뺀 값이 0보다 작음 — 계산한 값 "
                                         "그대로 | initial_order_amount=-500")}));
}

void SageCafe24MallSalesSourceTest::addOrdersSkipsOrderWithoutItems()
{
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T12:00:00+09:00"), {})}),
                            days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_shippingFee, 0.0);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 0.0);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral(
                 "OrderId=20261020-0000001 | 품주 목록이 비어 있음 — 셀 것이 없어 이 주문을 건너뜀 | items=0")}));
}

void SageCafe24MallSalesSourceTest::addOrdersSkipsCanceledBeforePaymentItemLines_data()
{
    QTest::addColumn<QString>("orderStatus");

    QTest::newRow("canceled before deposit C47") << QStringLiteral("C47");
    QTest::newRow("canceled before deposit C48") << QStringLiteral("C48");
    QTest::newRow("canceled before deposit C49") << QStringLiteral("C49");
}

void SageCafe24MallSalesSourceTest::addOrdersSkipsCanceledBeforePaymentItemLines()
{
    QFETCH(QString, orderStatus);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {orderItem(QStringLiteral("30000.00"), 3, orderStatus, 0)})}),
                            days, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(13);
    QCOMPARE(bin.m_productOrders, 0.0);
    QCOMPARE(bin.m_paidProductAmount, 0.0);
    QCOMPARE(bin.m_refundedProductAmount, 0.0);
    QCOMPARE(bin.m_shippingFee, 0.0);
}

void SageCafe24MallSalesSourceTest::addOrdersCountsItemBeforePayment_data()
{
    QTest::addColumn<QString>("orderStatus");

    QTest::newRow("before deposit N00") << QStringLiteral("N00");
    QTest::newRow("before deposit N02") << QStringLiteral("N02");
}

void SageCafe24MallSalesSourceTest::addOrdersCountsItemBeforePayment()
{
    QFETCH(QString, orderStatus);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {paidItem(QStringLiteral("9000.00")),
                                               orderItem(QStringLiteral("30000.00"), 3, orderStatus, 0)})}),
                            days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(13);
    QCOMPARE(bin.m_productOrders, 2.0);
    QCOMPARE(bin.m_paidProductAmount, 39000.0);
    QCOMPARE(bin.m_shippingFee, 2500.0);
    QCOMPARE(
        dataCheckNoteTexts(dataCheckNotes),
        QStringList({QStringLiteral("OrderId=20261020-0000001 ItemCode=20261020-0000001-01 | 결제일 조회에 결제 전 "
                                    "상태 — 받은 그대로 셈 | order_status=%1")
                         .arg(orderStatus)}));
}

void SageCafe24MallSalesSourceTest::addOrdersKeepsShippingFeeWhenOneLineIsPaid()
{
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {orderItem(QStringLiteral("30000.00"), 3, QStringLiteral("C47"), 0),
                                               paidItem(QStringLiteral("9000.00"))})}),
                            days, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(13);
    QCOMPARE(bin.m_productOrders, 1.0);
    QCOMPARE(bin.m_paidProductAmount, 9000.0);
    QCOMPARE(bin.m_shippingFee, 2500.0);
}

void SageCafe24MallSalesSourceTest::addOrdersAcceptsEveryDocumentedStatusAfterPayment()
{
    const QStringList statuses = {
        QStringLiteral("N01"), QStringLiteral("N03"), QStringLiteral("N10"), QStringLiteral("N20"),
        QStringLiteral("N21"), QStringLiteral("N22"), QStringLiteral("N30"), QStringLiteral("N40"),
        QStringLiteral("N50"), QStringLiteral("C00"), QStringLiteral("C10"), QStringLiteral("C11"),
        QStringLiteral("C34"), QStringLiteral("C35"), QStringLiteral("C36"), QStringLiteral("C40"),
        QStringLiteral("C41"), QStringLiteral("C42"), QStringLiteral("C43"), QStringLiteral("C47"),
        QStringLiteral("C48"), QStringLiteral("C49"), QStringLiteral("R00"), QStringLiteral("R10"),
        QStringLiteral("R11"), QStringLiteral("R12"), QStringLiteral("R13"), QStringLiteral("R20"),
        QStringLiteral("R30"), QStringLiteral("R31"), QStringLiteral("R34"), QStringLiteral("R35"),
        QStringLiteral("R36"), QStringLiteral("R40"), QStringLiteral("R41"), QStringLiteral("R42"),
        QStringLiteral("R43"), QStringLiteral("E00"), QStringLiteral("E10"), QStringLiteral("E11"),
        QStringLiteral("E12"), QStringLiteral("E13"), QStringLiteral("E20"), QStringLiteral("E30"),
        QStringLiteral("E31"), QStringLiteral("E32"), QStringLiteral("E33"), QStringLiteral("E34"),
        QStringLiteral("E35"), QStringLiteral("E36"), QStringLiteral("E40")};
    for (const QString& status : statuses) {
        QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
        SageMallFetchErrorDto error;
        QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                                  {orderItem(QStringLiteral("30000.00"), 3, status, 1)})}),
                                days, error),
                 qPrintable(status + QStringLiteral(": ") + causeThenDetail(error)));
    }
}

void SageCafe24MallSalesSourceTest::addOrdersCountsUnknownOrderStatus_data()
{
    QTest::addColumn<QString>("orderStatus");
    QTest::addColumn<double>("expectedProductOrders");

    QTest::newRow("N99") << QStringLiteral("N99") << 1.0;
    QTest::newRow("lowercase n40") << QStringLiteral("n40") << 1.0;
    QTest::newRow("E99 is an exchange line") << QStringLiteral("E99") << 0.0;
}

void SageCafe24MallSalesSourceTest::addOrdersCountsUnknownOrderStatus()
{
    QFETCH(QString, orderStatus);
    QFETCH(double, expectedProductOrders);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {withValue(paidItem(QStringLiteral("30000.00")),
                                                         QStringLiteral("order_status"), orderStatus)})}),
                            days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_productOrders, expectedProductOrders);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, expectedProductOrders * 30000.0);
    QCOMPARE(
        dataCheckNoteTexts(dataCheckNotes),
        QStringList({QStringLiteral("OrderId=20261020-0000001 ItemCode=20261020-0000001-01 | 공식 목록에 없는 품주 "
                                    "상태 — 다른 품주와 같은 규칙으로 셈 | order_status=%1")
                         .arg(orderStatus)}));
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenOrderStatusCannotBeRead_data()
{
    QTest::addColumn<QJsonValue>("orderStatus");
    QTest::addColumn<QString>("expectedError");

    QTest::newRow("number") << QJsonValue(40)
                            << QStringLiteral("CAFE24 주문 값을 읽을 수 없습니다. Key=order_status Value=40 (number)");
    QTest::newRow("empty") << QJsonValue(QString())
                           << QStringLiteral("CAFE24 주문 값을 읽을 수 없습니다. Key=order_status Value= (string)");
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenOrderStatusCannotBeRead()
{
    QFETCH(QJsonValue, orderStatus);
    QFETCH(QString, expectedError);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY(!addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {withValue(paidItem(QStringLiteral("30000.00")),
                                                         QStringLiteral("order_status"), orderStatus)})}),
                            days, error));

    QCOMPARE(causeThenDetail(error),
             expectedError + QStringLiteral(" OrderId=20261020-0000001 ItemCode=20261020-0000001-01"));
    QCOMPARE(daySum(days.at(0)).m_productOrders, 0.0);
}

void SageCafe24MallSalesSourceTest::addOrdersDeductsNothingFromCompletedLineWithZeroClaim_data()
{
    QTest::addColumn<QString>("orderStatus");

    const QStringList completedStatuses = {QStringLiteral("C40"), QStringLiteral("C41"), QStringLiteral("C42"),
                                           QStringLiteral("C43"), QStringLiteral("R40"), QStringLiteral("R41"),
                                           QStringLiteral("R42"), QStringLiteral("R43")};
    for (const QString& status : completedStatuses) {
        QTest::addRow("%s", qPrintable(status)) << status;
    }
}

void SageCafe24MallSalesSourceTest::addOrdersDeductsNothingFromCompletedLineWithZeroClaim()
{
    QFETCH(QString, orderStatus);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {orderItem(QStringLiteral("30000.00"), 3, orderStatus, 0)})}),
                            days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(13);
    QCOMPARE(bin.m_productOrders, 1.0);
    QCOMPARE(bin.m_paidProductAmount, 30000.0);
    QCOMPARE(bin.m_refundedProductAmount, 0.0);
    QCOMPARE(bin.m_refundedProductOrders, 0.0);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral("OrderId=20261020-0000001 ItemCode=20261020-0000001-01 | 완료 상태인데 클레임 "
                                         "수량 0 — 받은 값 그대로(차감 0) | claim_quantity=0 order_status=%1")
                              .arg(orderStatus)}));
}

void SageCafe24MallSalesSourceTest::addOrdersKeepsNegativeAmount_data()
{
    QTest::addColumn<QString>("target");
    QTest::addColumn<QString>("key");
    QTest::addColumn<QString>("shownKey");
    QTest::addColumn<double>("expectedPaidProductAmount");
    QTest::addColumn<double>("expectedShippingFee");

    QTest::newRow("item payment amount") << QStringLiteral("item") << QStringLiteral("payment_amount")
                                         << QStringLiteral("payment_amount") << -1.0 << 2500.0;
    QTest::newRow("additional discount") << QStringLiteral("computed item")
                                         << QStringLiteral("additional_discount_price")
                                         << QStringLiteral("additional_discount_price") << 30001.0 << 2500.0;
    QTest::newRow("coupon discount") << QStringLiteral("computed item") << QStringLiteral("coupon_discount_price")
                                     << QStringLiteral("coupon_discount_price") << 29001.0 << 2500.0;
    QTest::newRow("app item discount") << QStringLiteral("computed item") << QStringLiteral("app_item_discount_amount")
                                       << QStringLiteral("app_item_discount_amount") << 29001.0 << 2500.0;
    QTest::newRow("shipping fee discount")
        << QStringLiteral("initial amount") << QStringLiteral("shipping_fee_discount_amount")
        << QStringLiteral("initial_order_amount.shipping_fee_discount_amount") << 29000.0 << 2501.0;
    QTest::newRow("coupon shipping fee") << QStringLiteral("initial amount")
                                         << QStringLiteral("coupon_shipping_fee_amount")
                                         << QStringLiteral("initial_order_amount.coupon_shipping_fee_amount") << 29000.0
                                         << 2501.0;
}

void SageCafe24MallSalesSourceTest::addOrdersKeepsNegativeAmount()
{
    QFETCH(QString, target);
    QFETCH(QString, key);
    QFETCH(QString, shownKey);
    QFETCH(double, expectedPaidProductAmount);
    QFETCH(double, expectedShippingFee);
    QJsonObject item = paidItem(QStringLiteral("29000.00"));
    if (target == QStringLiteral("computed item")) {
        item = withValue(item, QStringLiteral("payment_amount"), QJsonValue(QJsonValue::Null));
    }
    if (target != QStringLiteral("initial amount")) {
        item = withValue(item, key, QStringLiteral("-1.00"));
    }
    QJsonObject negativeOrder = order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), {item});
    if (target == QStringLiteral("initial amount")) {
        negativeOrder =
            withValue(negativeOrder, QStringLiteral("initial_order_amount"),
                      withValue(orderAmount(QStringLiteral("2500.00"), QStringLiteral("0.00"), QStringLiteral("0.00")),
                                key, QStringLiteral("-1.00")));
    }
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({negativeOrder}), days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    const QString subject = target == QStringLiteral("initial amount")
                                ? QStringLiteral("OrderId=20261020-0000001")
                                : QStringLiteral("OrderId=20261020-0000001 ItemCode=20261020-0000001-01");
    QCOMPARE(daySum(days.at(0)).m_productOrders, 1.0);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, expectedPaidProductAmount);
    QCOMPARE(daySum(days.at(0)).m_shippingFee, expectedShippingFee);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({subject + QStringLiteral(" | 금액이 0보다 작음 — 받은 값 그대로 | %1=-1.00").arg(shownKey)}));
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenRowIsNotObject_data()
{
    QTest::addColumn<bool>("isItem");
    QTest::addColumn<QJsonValue>("row");
    QTest::addColumn<QString>("expectedError");

    QTest::newRow("order number")
        << false << QJsonValue(5)
        << QStringLiteral("CAFE24 주문 응답의 항목이 객체가 아닙니다. Key=orders Index=1 Value=5 (number)");
    QTest::newRow("order null") << false << QJsonValue(QJsonValue::Null)
                                << QStringLiteral(
                                       "CAFE24 주문 응답의 항목이 객체가 아닙니다. Key=orders Index=1 Value= (null)");
    QTest::newRow("item text") << true << QJsonValue(QStringLiteral("item"))
                               << QStringLiteral("CAFE24 주문 응답의 항목이 객체가 아닙니다. Key=items Index=1 "
                                                 "Value=item (string) OrderId=20261020-0000001");
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenRowIsNotObject()
{
    QFETCH(bool, isItem);
    QFETCH(QJsonValue, row);
    QFETCH(QString, expectedError);
    QJsonObject paid =
        paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("1000.00"));
    QJsonArray orders{paidOrder(QStringLiteral("20261020-0000009"), QStringLiteral("2026-10-20T09:00:00+09:00"),
                                QStringLiteral("500.00"))};
    if (isItem) {
        QJsonArray items = paid.value(QStringLiteral("items")).toArray();
        items.append(row);
        paid.insert(QStringLiteral("items"), items);
        orders = QJsonArray{paid};
    } else {
        orders.append(row);
    }
    const QByteArray body =
        QJsonDocument(QJsonObject{{QStringLiteral("orders"), orders}}).toJson(QJsonDocument::Compact);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY(!addOrdersOfDay(body, days, error));

    QCOMPARE(causeThenDetail(error), expectedError);
}

void SageCafe24MallSalesSourceTest::addOrdersAddsReceivedOrderIdsOfSkippedOrders()
{
    const QByteArray body = ordersPage(
        {paidOrder(QStringLiteral("1"), QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("1000.00")),
         withValue(
             paidOrder(QStringLiteral("2"), QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("1000.00")),
             QStringLiteral("order_place_id"), QStringLiteral("shopn")),
         paidOrder(QStringLiteral("3"), QStringLiteral("2026-10-21T10:00:00+09:00"), QStringLiteral("1000.00")),
         paidOrder(QStringLiteral("1"), QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("1000.00"))});
    QSet<QString> seenOrderIds;
    QSet<QString> receivedOrderIds{QStringLiteral("0")};
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, pastUntil(), SageCafe24OrderPlaces{}, seenOrderIds,
                                                  receivedOrderIds, days, orderCount, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(orderCount, 4);
    QCOMPARE(receivedOrderIds,
             QSet<QString>({QStringLiteral("0"), QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3")}));
    QCOMPARE(seenOrderIds, QSet<QString>({QStringLiteral("1")}));
}

void SageCafe24MallSalesSourceTest::addOrdersSkipsOrdersCountedBySmartStoreAndCoupang()
{
    const QList<QJsonValue> countedPlaces = {QStringLiteral("cafe24"),   QStringLiteral("mobile"),
                                             QStringLiteral("mobile_d"), QStringLiteral("NCHECKOUT"),
                                             QStringLiteral("sk11st"),   QJsonValue(QJsonValue::Undefined)};
    const QList<QJsonValue> skippedPlaces = {QStringLiteral("shopn"), QStringLiteral("coupang")};
    QList<QJsonObject> orders = {
        withValue(paidOrder(QStringLiteral("20261020-0000099"), QStringLiteral("2026-10-20T09:00:00+09:00"),
                            QStringLiteral("10000.00")),
                  QStringLiteral("market_id"), QStringLiteral("coupang"))};
    int number = 1;
    const QList<QJsonValue> places = countedPlaces + skippedPlaces;
    for (const QJsonValue& place : places) {
        orders.append(withValue(paidOrder(QStringLiteral("20261020-%1").arg(number, 7, 10, QLatin1Char('0')),
                                          QStringLiteral("2026-10-20T09:00:00+09:00"), QStringLiteral("10000.00")),
                                QStringLiteral("order_place_id"), place));
        ++number;
    }
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage(orders), days, error), qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(9);
    QCOMPARE(bin.m_productOrders, 7.0);
    QCOMPARE(bin.m_paidProductAmount, 70000.0);
    QCOMPARE(bin.m_shippingFee, 17500.0);
}

void SageCafe24MallSalesSourceTest::addOrdersFiltersOrderPlacesBySetting_data()
{
    QTest::addColumn<bool>("isSmartstoreIncluded");
    QTest::addColumn<bool>("isCoupangIncluded");
    QTest::addColumn<bool>("isOtherMarketIncluded");
    QTest::addColumn<QJsonValue>("orderPlaceId");
    QTest::addColumn<bool>("isCounted");

    QTest::newRow("smartstore off") << false << true << true << QJsonValue(QStringLiteral("shopn")) << false;
    QTest::newRow("smartstore on") << true << false << false << QJsonValue(QStringLiteral("shopn")) << true;
    QTest::newRow("coupang off") << true << false << true << QJsonValue(QStringLiteral("coupang")) << false;
    QTest::newRow("coupang on") << false << true << false << QJsonValue(QStringLiteral("coupang")) << true;
    const QStringList otherMarkets = {QStringLiteral("inpark"), QStringLiteral("auction"), QStringLiteral("sk11st"),
                                      QStringLiteral("gmarket")};
    for (const QString& otherMarket : otherMarkets) {
        QTest::addRow("%s off", qPrintable(otherMarket)) << true << true << false << QJsonValue(otherMarket) << false;
        QTest::addRow("%s on", qPrintable(otherMarket)) << false << false << true << QJsonValue(otherMarket) << true;
    }
    const QStringList ownPlaces = {QStringLiteral("cafe24"),    QStringLiteral("mobile"),    QStringLiteral("mobile_d"),
                                   QStringLiteral("NCHECKOUT"), QStringLiteral("newmarket"), QString()};
    for (const QString& ownPlace : ownPlaces) {
        QTest::addRow("own %s with all markets off", qPrintable(ownPlace))
            << false << false << false << QJsonValue(ownPlace) << true;
    }
    QTest::newRow("missing with all markets off")
        << false << false << false << QJsonValue(QJsonValue::Undefined) << true;
    QTest::newRow("null with all markets off") << false << false << false << QJsonValue(QJsonValue::Null) << true;
}

void SageCafe24MallSalesSourceTest::addOrdersFiltersOrderPlacesBySetting()
{
    QFETCH(bool, isSmartstoreIncluded);
    QFETCH(bool, isCoupangIncluded);
    QFETCH(bool, isOtherMarketIncluded);
    QFETCH(QJsonValue, orderPlaceId);
    QFETCH(bool, isCounted);
    SageCafe24OrderPlaces orderPlaces;
    orderPlaces.m_isSmartstoreIncluded = isSmartstoreIncluded;
    orderPlaces.m_isCoupangIncluded = isCoupangIncluded;
    orderPlaces.m_isOtherMarketIncluded = isOtherMarketIncluded;
    const QByteArray body = ordersPage({withValue(
        paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T09:00:00+09:00"), QStringLiteral("10000.00")),
        QStringLiteral("order_place_id"), orderPlaceId)});
    QSet<QString> seenOrderIds;
    QSet<QString> receivedOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, testUntil(), orderPlaces, seenOrderIds, receivedOrderIds, days,
                                                  orderCount, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(9);
    QCOMPARE(bin.m_productOrders, isCounted ? 1.0 : 0.0);
    QCOMPARE(bin.m_paidProductAmount, isCounted ? 10000.0 : 0.0);
    QCOMPARE(bin.m_shippingFee, isCounted ? 2500.0 : 0.0);
    QCOMPARE(orderCount, 1);
}

void SageCafe24MallSalesSourceTest::addOrdersSkipsExchangedItemLines()
{
    const QJsonObject exchangedItem =
        withValue(paidItem(QStringLiteral("29000.00")), QStringLiteral("order_status"), QStringLiteral("E40"));
    const QJsonObject requestedExchangeItem =
        withValue(paidItem(QStringLiteral("15000.00")), QStringLiteral("order_status"), QStringLiteral("E00"));
    const QJsonObject replacementItem =
        withValue(paidItem(QStringLiteral("29000.00")), QStringLiteral("order_status"), QStringLiteral("N01"));
    const QByteArray body = ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"),
                                              {exchangedItem, requestedExchangeItem, replacementItem})});
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(body, days, error), qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(10);
    QCOMPARE(bin.m_productOrders, 1.0);
    QCOMPARE(bin.m_paidProductAmount, 29000.0);
    QCOMPARE(bin.m_refundedProductAmount, 0.0);
    QCOMPARE(bin.m_shippingFee, 2500.0);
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
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {orderItem(QStringLiteral("30000.00"), 3, orderStatus, claimQuantity)})}),
                            days, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(13);
    QCOMPARE(bin.m_productOrders, 1.0);
    QCOMPARE(bin.m_paidProductAmount, 30000.0);
    QCOMPARE(bin.m_refundedProductAmount, refundedProductAmount);
    QCOMPARE(bin.m_refundedProductOrders, refundedProductOrders);
    QCOMPARE(bin.m_shippingFee, 2500.0);
}

void SageCafe24MallSalesSourceTest::addOrdersReadsEmptyClaimQuantityByStatus_data()
{
    QTest::addColumn<QString>("orderStatus");
    QTest::addColumn<QJsonValue>("claimQuantity");
    QTest::addColumn<double>("refundedProductAmount");
    QTest::addColumn<double>("refundedProductOrders");

    QTest::newRow("cancel completed null") << QStringLiteral("C40") << QJsonValue(QJsonValue::Null) << 30000.0 << 1.0;
    QTest::newRow("cancel completed empty") << QStringLiteral("C43") << QJsonValue(QString()) << 30000.0 << 1.0;
    QTest::newRow("return completed missing")
        << QStringLiteral("R41") << QJsonValue(QJsonValue::Undefined) << 30000.0 << 1.0;
    QTest::newRow("cancel requested null") << QStringLiteral("C00") << QJsonValue(QJsonValue::Null) << 0.0 << 0.0;
    QTest::newRow("delivered null") << QStringLiteral("N40") << QJsonValue(QJsonValue::Null) << 0.0 << 0.0;
}

void SageCafe24MallSalesSourceTest::addOrdersReadsEmptyClaimQuantityByStatus()
{
    QFETCH(QString, orderStatus);
    QFETCH(QJsonValue, claimQuantity);
    QFETCH(double, refundedProductAmount);
    QFETCH(double, refundedProductOrders);
    const QJsonObject item = withValue(orderItem(QStringLiteral("30000.00"), 3, orderStatus, 0),
                                       QStringLiteral("claim_quantity"), claimQuantity);
    const QByteArray body =
        ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), {item})});
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(body, days, error), qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(10);
    QCOMPARE(bin.m_productOrders, 1.0);
    QCOMPARE(bin.m_paidProductAmount, 30000.0);
    QCOMPARE(bin.m_refundedProductAmount, refundedProductAmount);
    QCOMPARE(bin.m_refundedProductOrders, refundedProductOrders);
}

void SageCafe24MallSalesSourceTest::addOrdersComputesClaimQuantityOverQuantityAsReceived()
{
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {orderItem(QStringLiteral("30000.00"), 3, QStringLiteral("C40"), 4)})}),
                            days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(13);
    QCOMPARE(bin.m_paidProductAmount, 30000.0);
    QCOMPARE(bin.m_refundedProductAmount, 40000.0);
    QCOMPARE(bin.m_refundedProductOrders, 1.0);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral("OrderId=20261020-0000001 ItemCode=20261020-0000001-01 | 클레임 수량이 주문 "
                                         "수량보다 많음 — 받은 값 그대로 계산 | claim_quantity=4 quantity=3")}));
}

void SageCafe24MallSalesSourceTest::addOrdersDeductsWholeCompletedLineWhenQuantityIsZero()
{
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T13:00:00+09:00"),
                                              {orderItem(QStringLiteral("5000.00"), 0, QStringLiteral("C40"), 1)})}),
                            days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(13);
    QCOMPARE(bin.m_productOrders, 1.0);
    QCOMPARE(bin.m_paidProductAmount, 5000.0);
    QCOMPARE(bin.m_refundedProductAmount, 5000.0);
    QCOMPARE(bin.m_refundedProductOrders, 1.0);
    QCOMPARE(dataCheckNotes.size(), 2);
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
    QSet<QString> receivedOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, testUntil(), SageCafe24OrderPlaces{}, seenOrderIds,
                                                  receivedOrderIds, days, orderCount, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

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
    QSet<QString> receivedOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 19), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, pastUntil(), SageCafe24OrderPlaces{}, seenOrderIds,
                                                  receivedOrderIds, days, orderCount, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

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
    QSet<QString> receivedOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, pastUntil(), SageCafe24OrderPlaces{}, seenOrderIds,
                                                  receivedOrderIds, days, orderCount, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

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
    QSet<QString> receivedOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 19), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, testUntil(), SageCafe24OrderPlaces{}, seenOrderIds,
                                                  receivedOrderIds, days, orderCount, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(23).m_paidProductAmount, 1000.0);
    QCOMPARE(days.at(1).m_hourBins.at(14).m_paidProductAmount, 2000.0);
    QCOMPARE(daySum(days.at(1)).m_productOrders, 1.0);
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenPaymentDateCannotBeRead_data()
{
    QTest::addColumn<QJsonValue>("paymentDate");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("no offset") << QJsonValue(QStringLiteral("2026-10-20T10:00:00"))
                               << QStringLiteral("2026-10-20T10:00:00 (string)");
    QTest::newRow("date only") << QJsonValue(QStringLiteral("2026-10-20")) << QStringLiteral("2026-10-20 (string)");
    QTest::newRow("not a time") << QJsonValue(QStringLiteral("yesterday")) << QStringLiteral("yesterday (string)");
    QTest::newRow("missing") << QJsonValue(QJsonValue::Undefined) << QStringLiteral(" (missing)");
    QTest::newRow("null") << QJsonValue(QJsonValue::Null) << QStringLiteral(" (null)");
    QTest::newRow("number") << QJsonValue(20261020) << QStringLiteral("20261020 (number)");
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenPaymentDateCannotBeRead()
{
    QFETCH(QJsonValue, paymentDate);
    QFETCH(QString, shownValue);
    const QJsonObject unreadableOrder =
        withValue(paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("1000.00")),
                  QStringLiteral("payment_date"), paymentDate);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY(!addOrdersOfDay(ordersPage({unreadableOrder}), days, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("CAFE24 주문의 결제 시각을 읽을 수 없습니다. Key=payment_date Value=%1 "
                            "OrderId=20261020-0000001")
                 .arg(shownValue));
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
        << QStringLiteral("payment_amount") << QStringLiteral("29000 (number)");
    QTest::newRow("item payment amount with comma")
        << QStringLiteral("item") << QStringLiteral("payment_amount") << QJsonValue(QStringLiteral("29,000.00"))
        << QStringLiteral("payment_amount") << QStringLiteral("29,000.00 (string)");
    QTest::newRow("item payment amount nan")
        << QStringLiteral("item") << QStringLiteral("payment_amount") << QJsonValue(QStringLiteral("nan"))
        << QStringLiteral("payment_amount") << QStringLiteral("nan (string)");
    QTest::newRow("item payment amount inf")
        << QStringLiteral("item") << QStringLiteral("payment_amount") << QJsonValue(QStringLiteral("inf"))
        << QStringLiteral("payment_amount") << QStringLiteral("inf (string)");
    QTest::newRow("item payment amount minus inf")
        << QStringLiteral("item") << QStringLiteral("payment_amount") << QJsonValue(QStringLiteral("-inf"))
        << QStringLiteral("payment_amount") << QStringLiteral("-inf (string)");
    QTest::newRow("item payment amount bool")
        << QStringLiteral("item") << QStringLiteral("payment_amount") << QJsonValue(true)
        << QStringLiteral("payment_amount") << QStringLiteral("true (boolean)");
    QTest::newRow("initial order amount missing")
        << QStringLiteral("order") << QStringLiteral("initial_order_amount") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral("initial_order_amount") << QStringLiteral(" (missing)");
    QTest::newRow("initial order amount null")
        << QStringLiteral("order") << QStringLiteral("initial_order_amount") << QJsonValue(QJsonValue::Null)
        << QStringLiteral("initial_order_amount") << QStringLiteral(" (null)");
    QTest::newRow("shipping fee missing")
        << QStringLiteral("initial amount") << QStringLiteral("shipping_fee") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral("initial_order_amount.shipping_fee") << QStringLiteral(" (missing)");
    QTest::newRow("shipping fee nan") << QStringLiteral("initial amount") << QStringLiteral("shipping_fee")
                                      << QJsonValue(QStringLiteral("NaN"))
                                      << QStringLiteral("initial_order_amount.shipping_fee")
                                      << QStringLiteral("NaN (string)");
    QTest::newRow("shipping fee discount null")
        << QStringLiteral("initial amount") << QStringLiteral("shipping_fee_discount_amount")
        << QJsonValue(QJsonValue::Null) << QStringLiteral("initial_order_amount.shipping_fee_discount_amount")
        << QStringLiteral(" (null)");
    QTest::newRow("coupon shipping fee text")
        << QStringLiteral("initial amount") << QStringLiteral("coupon_shipping_fee_amount")
        << QJsonValue(QStringLiteral("free")) << QStringLiteral("initial_order_amount.coupon_shipping_fee_amount")
        << QStringLiteral("free (string)");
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
    SageMallFetchErrorDto error;

    QVERIFY(!addOrdersOfDay(ordersPage({unreadableOrder}), days, error));

    const QString suffix = target == QStringLiteral("item")
                               ? QStringLiteral(" OrderId=20261020-0000001 ItemCode=20261020-0000001-01")
                               : QStringLiteral(" OrderId=20261020-0000001");
    QCOMPARE(causeThenDetail(error),
             QStringLiteral("CAFE24 주문의 금액을 읽을 수 없습니다. Key=%1 Value=%2").arg(shownKey, shownValue) +
                 suffix);
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenQuantityCannotBeRead_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("quantity text") << QStringLiteral("quantity") << QJsonValue(QStringLiteral("1"))
                                   << QStringLiteral("1 (string)");
    QTest::newRow("quantity missing") << QStringLiteral("quantity") << QJsonValue(QJsonValue::Undefined)
                                      << QStringLiteral(" (missing)");
    QTest::newRow("claim quantity bool") << QStringLiteral("claim_quantity") << QJsonValue(true)
                                         << QStringLiteral("true (boolean)");
}

void SageCafe24MallSalesSourceTest::addOrdersKeepsQuantityOutOfRange_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("quantity zero") << QStringLiteral("quantity") << QJsonValue(0) << QStringLiteral("0");
    QTest::newRow("quantity fraction") << QStringLiteral("quantity") << QJsonValue(1.5) << QStringLiteral("1.5");
    QTest::newRow("claim quantity negative")
        << QStringLiteral("claim_quantity") << QJsonValue(-1) << QStringLiteral("-1");
    QTest::newRow("claim quantity fraction")
        << QStringLiteral("claim_quantity") << QJsonValue(0.5) << QStringLiteral("0.5");
}

void SageCafe24MallSalesSourceTest::addOrdersKeepsQuantityOutOfRange()
{
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(QString, shownValue);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"),
                                              {withValue(paidItem(QStringLiteral("29000.00")), key, value)})}),
                            days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_productOrders, 1.0);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 29000.0);
    QCOMPARE(daySum(days.at(0)).m_refundedProductAmount, 0.0);
    QCOMPARE(
        dataCheckNoteTexts(dataCheckNotes),
        QStringList({QStringLiteral("OrderId=20261020-0000001 ItemCode=20261020-0000001-01 | 수량이 정수가 아니거나 "
                                    "최솟값보다 작음 — 받은 값 그대로 | %1=%2")
                         .arg(key, shownValue)}));
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenQuantityCannotBeRead()
{
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(QString, shownValue);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY(!addOrdersOfDay(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"),
                                              {withValue(paidItem(QStringLiteral("29000.00")), key, value)})}),
                            days, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("CAFE24 품주의 수량을 읽을 수 없습니다. Key=%1 Value=%2 OrderId=20261020-0000001 "
                            "ItemCode=20261020-0000001-01")
                 .arg(key, shownValue));
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenOrderValueCannotBeRead_data()
{
    QTest::addColumn<bool>("isItemValue");
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("order id missing") << false << QStringLiteral("order_id") << QJsonValue(QJsonValue::Undefined)
                                      << QStringLiteral(" (missing)");
    QTest::newRow("order id number") << false << QStringLiteral("order_id") << QJsonValue(123)
                                     << QStringLiteral("123 (number)");
    QTest::newRow("order id bool") << false << QStringLiteral("order_id") << QJsonValue(true)
                                   << QStringLiteral("true (boolean)");
    QTest::newRow("order status missing")
        << true << QStringLiteral("order_status") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral(" (missing) OrderId=20261020-0000001 ItemCode=20261020-0000001-01");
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
    QSet<QString> receivedOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCafe24MallSalesSource::addOrders(ordersPage({isItemValue ? paid : withValue(paid, key, value)}),
                                                  testUntil(), SageCafe24OrderPlaces{}, seenOrderIds, receivedOrderIds,
                                                  days, orderCount, dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("CAFE24 주문 값을 읽을 수 없습니다. Key=%1 Value=%2").arg(key, shownValue));
    QVERIFY(seenOrderIds.isEmpty());
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenItemsIsNotArray_data()
{
    QTest::addColumn<QJsonValue>("items");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("missing") << QJsonValue(QJsonValue::Undefined) << QStringLiteral(" (missing)");
    QTest::newRow("null") << QJsonValue(QJsonValue::Null) << QStringLiteral(" (null)");
    QTest::newRow("object") << QJsonValue(QJsonObject{}) << QStringLiteral(" (object)");
}

void SageCafe24MallSalesSourceTest::addOrdersFailsWhenItemsIsNotArray()
{
    QFETCH(QJsonValue, items);
    QFETCH(QString, shownValue);
    const QJsonObject itemlessOrder =
        withValue(paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("1000.00")),
                  QStringLiteral("items"), items);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY(!addOrdersOfDay(ordersPage({itemlessOrder}), days, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("CAFE24 주문의 품주 목록을 읽을 수 없습니다. Key=items Value=%1 OrderId=20261020-0000001")
                 .arg(shownValue));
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
    SageMallFetchErrorDto error;

    QVERIFY(!addOrdersOfDay(body, days, error));

    QCOMPARE(error.m_cause, QStringLiteral("CAFE24 주문 응답을 읽을 수 없습니다."));
    QVERIFY(error.m_detail.isEmpty());
    QCOMPARE(error.m_serverResponse, QString::fromUtf8(body));
}

void SageCafe24MallSalesSourceTest::addOrdersAcceptsEmptyOrders()
{
    QSet<QString> seenOrderIds;
    QSet<QString> receivedOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 7;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(QByteArray("{\"orders\":[]}"), testUntil(), SageCafe24OrderPlaces{},
                                                  seenOrderIds, receivedOrderIds, days, orderCount, dataCheckNotes,
                                                  error),
             qPrintable(causeThenDetail(error)));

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
             QStringLiteral("order_place_id"), QStringLiteral("shopn")),
         paidOrder(QStringLiteral("3"), QStringLiteral("2026-10-21T10:00:00+09:00"), QStringLiteral("1000.00"))});
    QSet<QString> seenOrderIds;
    QSet<QString> receivedOrderIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    qsizetype orderCount = 0;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addOrders(body, pastUntil(), SageCafe24OrderPlaces{}, seenOrderIds,
                                                  receivedOrderIds, days, orderCount, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(orderCount, 3);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 1.0);
}

void SageCafe24MallSalesSourceTest::ordersQueryAsksPaymentDateRangeItemsAndPage()
{
    QCOMPARE(SageCafe24MallSalesSource::ordersQuery({QDate(2026, 10, 1), QDate(2026, 10, 31)}, 2000),
             QStringLiteral("date_type=pay_date&start_date=2026-10-01&end_date=2026-10-31&embed=items"
                            "&limit=1000&offset=2000"));
}

void SageCafe24MallSalesSourceTest::ordersCountQueryAsksPaymentDateRange()
{
    QCOMPARE(SageCafe24MallSalesSource::ordersCountQuery({QDate(2026, 10, 1), QDate(2026, 10, 31)}),
             QStringLiteral("date_type=pay_date&start_date=2026-10-01&end_date=2026-10-31"));
}

void SageCafe24MallSalesSourceTest::qStringToDoubleReadsNanAndInfinityAsNumbers_data()
{
    QTest::addColumn<QString>("text");

    QTest::newRow("nan") << QStringLiteral("nan");
    QTest::newRow("NaN") << QStringLiteral("NaN");
    QTest::newRow("inf") << QStringLiteral("inf");
    QTest::newRow("-inf") << QStringLiteral("-inf");
}

void SageCafe24MallSalesSourceTest::qStringToDoubleReadsNanAndInfinityAsNumbers()
{
    QFETCH(QString, text);
    bool isNumber = false;

    const double value = text.toDouble(&isNumber);

    QVERIFY(isNumber);
    QVERIFY(!std::isfinite(value));
}

void SageCafe24MallSalesSourceTest::readOrdersCountReadsWholeCount()
{
    qint64 count = -1;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::readOrdersCount(QByteArray("{\"count\":38}"), count, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(count, static_cast<qint64>(38));
    QVERIFY(dataCheckNotes.isEmpty());
}

void SageCafe24MallSalesSourceTest::readOrdersCountKeepsNegativeCount()
{
    qint64 count = 0;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::readOrdersCount(QByteArray("{\"count\":-1}"), count, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(count, static_cast<qint64>(-1));
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral(" | 주문 수가 0보다 작음 — 받은 값 그대로 비교 | count=-1")}));
}

void SageCafe24MallSalesSourceTest::readOrdersCountFailsWhenCountCannotBeRead_data()
{
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("missing") << QByteArray("{}") << QStringLiteral(" (missing)");
    QTest::newRow("text") << QByteArray("{\"count\":\"38\"}") << QStringLiteral("38 (string)");
    QTest::newRow("fraction") << QByteArray("{\"count\":1.5}") << QStringLiteral("1.5 (number)");
    QTest::newRow("null") << QByteArray("{\"count\":null}") << QStringLiteral(" (null)");
    QTest::newRow("not json") << QByteArray("oops") << QStringLiteral(" (missing)");
}

void SageCafe24MallSalesSourceTest::readOrdersCountFailsWhenCountCannotBeRead()
{
    QFETCH(QByteArray, body);
    QFETCH(QString, shownValue);
    qint64 count = -1;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCafe24MallSalesSource::readOrdersCount(body, count, dataCheckNotes, error));

    QCOMPARE(error.m_cause, QStringLiteral("CAFE24 주문 수 응답을 읽을 수 없습니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Key=count Value=%1").arg(shownValue));
    QCOMPARE(error.m_serverResponse, QString::fromUtf8(body));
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

void SageCafe24MallSalesSourceTest::analyticsApiUrlIsHttpsAnalyticsHost()
{
    QCOMPARE(SageCafe24MallSalesSource::analyticsApiUrl(QStringLiteral("/visitors/view")),
             QUrl(QStringLiteral("https://ca-api.cafe24data.com/visitors/view")));
}

void SageCafe24MallSalesSourceTest::visitorsQueryAsksOneDayByHour()
{
    QCOMPARE(SageCafe24MallSalesSource::visitorsQuery(QStringLiteral("myshop"), QDate(2026, 10, 20)),
             QStringLiteral("mall_id=myshop&shop_no=1&start_date=2026-10-20&end_date=2026-10-20&format_type=hour"
                            "&device_type=total&limit=1000"));
}

void SageCafe24MallSalesSourceTest::addVisitorsPutsVisitCountInDateHour()
{
    const QByteArray body = visitorsPage({visitorItem(0, 5), visitorItem(23, 7), visitorItem(10, 12)});
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 19), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addVisitors(body, QDate(2026, 10, 20), days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(1).m_hourBins.at(0).m_visitors, 5.0);
    QCOMPARE(days.at(1).m_hourBins.at(23).m_visitors, 7.0);
    QCOMPARE(days.at(1).m_hourBins.at(10).m_visitors, 12.0);
    QCOMPARE(daySum(days.at(1)).m_visitors, 24.0);
    QCOMPARE(daySum(days.at(1)).m_productOrders, 0.0);
    QCOMPARE(daySum(days.at(0)).m_visitors, 0.0);
    QVERIFY(!days.at(0).m_isVisitorsProvided);
    QVERIFY(days.at(1).m_isVisitorsProvided);
}

void SageCafe24MallSalesSourceTest::addVisitorsReadsNumericStrings()
{
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY2(addVisitorsOfDays(visitorsPage({visitorItem(QStringLiteral("09"), QStringLiteral("15"))}), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(9).m_visitors, 15.0);
}

void SageCafe24MallSalesSourceTest::addVisitorsIgnoresDateOutsideDays()
{
    const QByteArray body = visitorsPage({visitorItem(10, 3), visitorItem(11, 4)});
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 19), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCafe24MallSalesSource::addVisitors(body, QDate(2026, 10, 21), days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_visitors, 0.0);
    QCOMPARE(daySum(days.at(1)).m_visitors, 0.0);
    QVERIFY(!days.at(0).m_isVisitorsProvided);
    QVERIFY(!days.at(1).m_isVisitorsProvided);
}

void SageCafe24MallSalesSourceTest::addVisitorsFailsWhenValueCannotBeRead_data()
{
    QTest::addColumn<QJsonObject>("item");
    QTest::addColumn<QString>("expectedError");

    const QJsonObject item = visitorItem(10, 5);
    QTest::newRow("hour fraction") << withValue(item, QStringLiteral("hour"), 9.5)
                                   << QStringLiteral("CAFE24 방문자 값을 읽을 수 없습니다. Key=hour Value=9.5");
    QTest::newRow("hour text") << withValue(item, QStringLiteral("hour"), QStringLiteral("ten"))
                               << QStringLiteral("CAFE24 방문자 값을 읽을 수 없습니다. Key=hour Value=ten");
    QTest::newRow("hour missing") << QJsonObject{{QStringLiteral("visit_count"), 5}}
                                  << QStringLiteral("CAFE24 방문자 값을 읽을 수 없습니다. Key=hour Value=");
    QTest::newRow("visit count text") << withValue(item, QStringLiteral("visit_count"), QStringLiteral("many"))
                                      << QStringLiteral(
                                             "CAFE24 방문자 값을 읽을 수 없습니다. Key=visit_count Value=many");
    QTest::newRow("visit count bool") << withValue(item, QStringLiteral("visit_count"), true)
                                      << QStringLiteral(
                                             "CAFE24 방문자 값을 읽을 수 없습니다. Key=visit_count Value=true");
    QTest::newRow("visit count missing") << QJsonObject{{QStringLiteral("hour"), 10}}
                                         << QStringLiteral(
                                                "CAFE24 방문자 값을 읽을 수 없습니다. Key=visit_count Value=");
}

void SageCafe24MallSalesSourceTest::addVisitorsFailsWhenValueCannotBeRead()
{
    QFETCH(QJsonObject, item);
    QFETCH(QString, expectedError);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY(!addVisitorsOfDays(visitorsPage({item}), days, error));

    QCOMPARE(causeThenDetail(error), expectedError);
}

void SageCafe24MallSalesSourceTest::addVisitorsAddsRepeatedHour()
{
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addVisitorsOfDays(visitorsPage({visitorItem(10, 5), visitorItem(QStringLiteral("10"), 6)}), days,
                               dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(10).m_visitors, 11.0);
    QVERIFY(days.at(0).m_isVisitorsProvided);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral(
                 "Date=2026-10-20 | 방문자 응답에 같은 시간이 또 있음 — 두 값을 더함 | hour=10 visit_count=6")}));
}

void SageCafe24MallSalesSourceTest::addVisitorsSkipsHourOutsideDay_data()
{
    QTest::addColumn<QJsonValue>("hour");
    QTest::addColumn<QString>("shownHour");

    QTest::newRow("hour 24") << QJsonValue(24) << QStringLiteral("24");
    QTest::newRow("hour below zero") << QJsonValue(-1) << QStringLiteral("-1");
    QTest::newRow("hour string 24") << QJsonValue(QStringLiteral("24")) << QStringLiteral("24");
}

void SageCafe24MallSalesSourceTest::addVisitorsSkipsHourOutsideDay()
{
    QFETCH(QJsonValue, hour);
    QFETCH(QString, shownHour);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addVisitorsOfDays(visitorsPage({visitorItem(9, 3), visitorItem(hour, 5)}), days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_visitors, 3.0);
    QVERIFY(days.at(0).m_isVisitorsProvided);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral("Date=2026-10-20 | 방문자 시간이 하루 범위 밖 — 넣을 칸이 없어 이 항목을 "
                                         "건너뜀 | hour=%1 visit_count=5")
                              .arg(shownHour)}));
}

void SageCafe24MallSalesSourceTest::addVisitorsKeepsNegativeVisitCount()
{
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(addVisitorsOfDays(visitorsPage({visitorItem(10, -1)}), days, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(10).m_visitors, -1.0);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral(
                 "Date=2026-10-20 | 방문자 수가 0보다 작음 — 받은 값 그대로 | hour=10 visit_count=-1")}));
}

void SageCafe24MallSalesSourceTest::addVisitorsFailsWithoutSingleArrayKey_data()
{
    QTest::addColumn<QByteArray>("body");

    const QByteArray items = QJsonDocument(QJsonArray{visitorItem(10, 5)}).toJson(QJsonDocument::Compact);
    QTest::newRow("no array") << QByteArray("{\"view\":{}}");
    QTest::newRow("empty object") << QByteArray("{}");
    QTest::newRow("two arrays") << QByteArray("{\"view\":") + items + ",\"links\":[]}";
    QTest::newRow("top level array") << items;
    QTest::newRow("not json") << QByteArray("oops");
}

void SageCafe24MallSalesSourceTest::addVisitorsFailsWithoutSingleArrayKey()
{
    QFETCH(QByteArray, body);
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    SageMallFetchErrorDto error;

    QVERIFY(!addVisitorsOfDays(body, days, error));

    QCOMPARE(error.m_cause, QStringLiteral("CAFE24 방문자 응답을 읽을 수 없습니다."));
    QCOMPARE(error.m_serverResponse, QString::fromUtf8(body));
    QVERIFY(!days.at(0).m_isVisitorsProvided);
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesFailsWithoutKeys()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(unusedApiUrl(), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(unusedApiUrl(), unusedAnalyticsApiUrl(), limiter, tokenSource, settings,
                                           dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("연동 정보가 없는 쇼핑몰입니다. Mall=cafe24"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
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
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(unusedApiUrl(), unusedAnalyticsApiUrl(), limiter, tokenSource, settings,
                                           dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), QDateTime()),
                                     notCanceled(), days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("받을 끝 시각이 없습니다. Mall=cafe24"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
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
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(unusedApiUrl(), unusedAnalyticsApiUrl(), limiter, tokenSource, settings,
                                           dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20),
                                                   kstDateTime(QDate(2026, 10, 19), QTime(23, 59, 55))),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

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
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(1999),
                    okResponse(generatedOrdersPage(1, 1000, QStringLiteral("2026-10-20T10:20:30+09:00"))),
                    okResponse(generatedOrdersPage(1001, 999, QStringLiteral("2026-10-20T13:05:00+09:00"))),
                    okResponse(visitorsPage({}))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                countRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20")),
                                ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 0),
                                ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 1000),
                                visitorsRequestLine(QByteArray("2026-10-20"))}));
    QVERIFY2(served.m_requests.at(1).contains(bearerHeader(QByteArray("access-1"))),
             served.m_requests.at(1).constData());
    QVERIFY2(served.m_requests.at(2).contains(bearerHeader(QByteArray("access-1"))),
             served.m_requests.at(2).constData());
    QVERIFY2(served.m_requests.at(3).contains(bearerHeader(QByteArray("access-1"))),
             served.m_requests.at(3).constData());
    QCOMPARE(settings.credential(SageMall::Cafe24, SAGE_MALL_KEY_REFRESH_TOKEN).value_or(QString()),
             QStringLiteral("refresh-2"));
    QCOMPARE(days.size(), 1);
    QCOMPARE(days.at(0).m_date, QDate(2026, 10, 20));
    QCOMPARE(days.at(0).m_hourBins.size(), 24);
    QVERIFY(days.at(0).m_isVisitorsProvided);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_productOrders, 1000.0);
    QCOMPARE(days.at(0).m_hourBins.at(13).m_productOrders, 999.0);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 1999000.0);
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesFollowsOrderPlacesInSettingsFile_data()
{
    QTest::addColumn<bool>("isSmartstoreIncludedWritten");
    QTest::addColumn<double>("smartstoreHourOrders");

    QTest::newRow("default") << false << 0.0;
    QTest::newRow("smartstore included") << true << 1.0;
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesFollowsOrderPlacesInSettingsFile()
{
    QFETCH(bool, isSmartstoreIncludedWritten);
    QFETCH(double, smartstoreHourOrders);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString filePath = directory.filePath(QStringLiteral("sageremy.ini"));
    const SageMallSettingsRepository settings(filePath);
    QVERIFY(saveCafe24Keys(settings));
    if (isSmartstoreIncludedWritten) {
        QSettings settingsFile(filePath, QSettings::IniFormat);
        settingsFile.setValue(QStringLiteral("cafe24_order_places/smartstore_included"), true);
        settingsFile.sync();
        QCOMPARE(settingsFile.status(), QSettings::NoError);
    }
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(
        server,
        {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(2),
         okResponse(ordersPage(
             {paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T09:00:00+09:00"), QStringLiteral("10000.00")),
              withValue(paidOrder(QStringLiteral("20261020-0000002"), QStringLiteral("2026-10-20T11:00:00+09:00"),
                                  QStringLiteral("20000.00")),
                        QStringLiteral("order_place_id"), QStringLiteral("shopn"))})),
         okResponse(visitorsPage({}))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.size(), 1);
    QCOMPARE(days.at(0).m_hourBins.at(9).m_productOrders, 1.0);
    QCOMPARE(days.at(0).m_hourBins.at(11).m_productOrders, smartstoreHourOrders);
    QCOMPARE(days.at(0).m_hourBins.at(11).m_paidProductAmount, smartstoreHourOrders * 20000.0);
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
    QList<QByteArray> responses = {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")),
                                   countResponse(0), okResponse(ordersPage({})), countResponse(0),
                                   okResponse(ordersPage({}))};
    for (int day = 0; day < 35; ++day) {
        responses.append(okResponse(visitorsPage({})));
    }
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 9, 1), QDate(2026, 10, 5), pastUntil()), notCanceled(),
                                     days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                countRequestLine(QByteArray("2026-09-01"), QByteArray("2026-10-01")),
                                ordersRequestLine(QByteArray("2026-09-01"), QByteArray("2026-10-01"), 0),
                                countRequestLine(QByteArray("2026-10-02"), QByteArray("2026-10-05")),
                                ordersRequestLine(QByteArray("2026-10-02"), QByteArray("2026-10-05"), 0)}) +
                 dayVisitorsRequestLines(QDate(2026, 9, 1), QDate(2026, 10, 5)));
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
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(0),
                    okResponse(ordersPage({})), okResponse(visitorsPage({})), unauthorizedResponse(),
                    tokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3")), countResponse(1),
                    okResponse(ordersPage({paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"),
                                                     QStringLiteral("8000.00"))})),
                    okResponse(visitorsPage({}))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> firstDays;
    QList<SageSalesDayDto> secondDays;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 19), QDate(2026, 10, 19), testUntil()),
                                     notCanceled(), firstDays, error),
             qPrintable(causeThenDetail(error)));
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), secondDays, error),
             qPrintable(causeThenDetail(error)));

    const QByteArray secondDayCountRequestLine = countRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"));
    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                countRequestLine(QByteArray("2026-10-19"), QByteArray("2026-10-19")),
                                ordersRequestLine(QByteArray("2026-10-19"), QByteArray("2026-10-19"), 0),
                                visitorsRequestLine(QByteArray("2026-10-19")), secondDayCountRequestLine,
                                SAGE_TEST_TOKEN_REQUEST_LINE, secondDayCountRequestLine,
                                ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 0),
                                visitorsRequestLine(QByteArray("2026-10-20"))}));
    QVERIFY2(served.m_requests.at(4).contains(bearerHeader(QByteArray("access-1"))),
             served.m_requests.at(4).constData());
    QVERIFY2(served.m_requests.at(5).contains(QByteArray("grant_type=refresh_token&refresh_token=refresh-2")),
             served.m_requests.at(5).constData());
    QVERIFY2(served.m_requests.at(6).contains(bearerHeader(QByteArray("access-2"))),
             served.m_requests.at(6).constData());
    QVERIFY2(served.m_requests.at(8).contains(bearerHeader(QByteArray("access-2"))),
             served.m_requests.at(8).constData());
    QCOMPARE(settings.credential(SageMall::Cafe24, SAGE_MALL_KEY_REFRESH_TOKEN).value_or(QString()),
             QStringLiteral("refresh-3"));
    QCOMPARE(daySum(secondDays.at(0)).m_paidProductAmount, 8000.0);
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesReportsHttpFailure_data()
{
    QTest::addColumn<QByteArray>("response");
    QTest::addColumn<QString>("expectedCause");
    QTest::addColumn<QString>("expectedServerResponse");
    QTest::addColumn<int>("connectionCount");

    QTest::newRow("unauthorized with new token")
        << unauthorizedResponse() << QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.")
        << QStringLiteral("{\"error\":{\"code\":401,\"message\":\"Invalid access_token\"}}") << 2;
    QTest::newRow("server error retried once")
        << httpResponse(QByteArray("500 Internal Server Error"), QByteArray("oops"))
        << QStringLiteral("연결 실패 (HTTP 500)") << QStringLiteral("oops") << 3;
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesReportsHttpFailure()
{
    QFETCH(QByteArray, response);
    QFETCH(QString, expectedCause);
    QFETCH(QString, expectedServerResponse);
    QFETCH(int, connectionCount);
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
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(causeThenDetail(error), expectedCause);
    QCOMPARE(error.m_serverResponse, expectedServerResponse);
    QCOMPARE(served.m_connectionCount, connectionCount);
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
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(1000),
                    okResponse(generatedOrdersPage(1, 1000, QStringLiteral("2026-10-20T10:20:30+09:00")))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(
        hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
        [&served]() { return served.m_connectionCount >= 3; }, days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("요청이 취소되었습니다. Mall=cafe24"));
    QCOMPARE(served.m_connectionCount, 3);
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
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(16000),
                    okResponse(otherDayOrdersPage(1000))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("CAFE24 주문이 너무 많아 한 조회 구간에서 다 받을 수 없습니다. Key=offset Value=16000"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QCOMPARE(served.m_connectionCount, 18);
    QCOMPARE(requestLines(served).constLast(),
             ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 15000));
    QVERIFY(days.isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesAddsVisitorsAfterOrders()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(1),
                    okResponse(ordersPage({paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:21:35+09:00"),
                                                     QStringLiteral("29000.00"))})),
                    okResponse(visitorsPage({visitorItem(9, 30)})),
                    okResponse(visitorsPage({visitorItem(10, 32), visitorItem(11, 5)}))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 19), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(requestLines(served),
             QList<QByteArray>(
                 {SAGE_TEST_TOKEN_REQUEST_LINE, countRequestLine(QByteArray("2026-10-19"), QByteArray("2026-10-20")),
                  ordersRequestLine(QByteArray("2026-10-19"), QByteArray("2026-10-20"), 0),
                  visitorsRequestLine(QByteArray("2026-10-19")), visitorsRequestLine(QByteArray("2026-10-20"))}));
    QVERIFY2(served.m_requests.at(3).contains(bearerHeader(QByteArray("access-1"))),
             served.m_requests.at(3).constData());
    QCOMPARE(days.size(), 2);
    QVERIFY(days.at(0).m_isVisitorsProvided);
    QVERIFY(days.at(1).m_isVisitorsProvided);
    QCOMPARE(days.at(0).m_hourBins.at(9).m_visitors, 30.0);
    QCOMPARE(days.at(1).m_hourBins.at(10).m_visitors, 32.0);
    QCOMPARE(days.at(1).m_hourBins.at(10).m_paidProductAmount, 29000.0);
    QCOMPARE(days.at(1).m_hourBins.at(11).m_visitors, 5.0);
    QCOMPARE(daySum(days.at(1)).m_visitors, 37.0);
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesKeepsSalesWithoutVisitorsWhenVisitorsAreForbidden()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(1),
                    okResponse(ordersPage({paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-09-02T03:00:00+09:00"),
                                                     QStringLiteral("8000.00"))})),
                    countResponse(0), okResponse(ordersPage({})), okResponse(visitorsPage({visitorItem(3, 4)})),
                    forbiddenResponse()},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QTest::ignoreMessage(QtWarningMsg,
                         QRegularExpression(QStringLiteral("^CAFE24 방문자를 받지 못해 .* Date=2026-09-02 "
                                                           "Cause=권한이 없습니다")));
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 9, 1), QDate(2026, 10, 5), pastUntil()), notCanceled(),
                                     days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(requestLines(served),
             QList<QByteArray>(
                 {SAGE_TEST_TOKEN_REQUEST_LINE, countRequestLine(QByteArray("2026-09-01"), QByteArray("2026-10-01")),
                  ordersRequestLine(QByteArray("2026-09-01"), QByteArray("2026-10-01"), 0),
                  countRequestLine(QByteArray("2026-10-02"), QByteArray("2026-10-05")),
                  ordersRequestLine(QByteArray("2026-10-02"), QByteArray("2026-10-05"), 0),
                  visitorsRequestLine(QByteArray("2026-09-01")), visitorsRequestLine(QByteArray("2026-09-02"))}));
    QCOMPARE(days.size(), 35);
    QCOMPARE(days.at(1).m_hourBins.at(3).m_paidProductAmount, 8000.0);
    for (const SageSalesDayDto& day : std::as_const(days)) {
        QVERIFY(!day.m_isVisitorsProvided);
        QCOMPARE(daySum(day).m_visitors, 0.0);
    }
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesKeepsSalesWithoutVisitorsWhenVisitorsFail_data()
{
    QTest::addColumn<QList<QByteArray>>("visitorsResponses");
    QTest::addColumn<int>("visitorsRequestCount");
    QTest::addColumn<QString>("causeStart");

    QTest::newRow("server error retried once")
        << QList<QByteArray>{httpResponse(QByteArray("500 Internal Server Error"), QByteArray("oops"))} << 2
        << QStringLiteral("연결 실패 (HTTP 500)");
    QTest::newRow("bad request") << QList<QByteArray>{httpResponse(QByteArray("400 Bad Request"),
                                                                   QByteArray("{\"error\":\"date\"}"))}
                                 << 1 << QStringLiteral("요청을 서버가 거부했습니다 (HTTP 400)");
    QTest::newRow("unreadable body") << QList<QByteArray>{okResponse(QByteArray("{\"view\":{}}"))} << 1
                                     << QStringLiteral("CAFE24 방문자 응답을 읽을 수 없습니다.");
    QTest::newRow("second day fails") << QList<QByteArray>{okResponse(visitorsPage({visitorItem(9, 30)})),
                                                           okResponse(
                                                               visitorsPage({visitorItem(QStringLiteral("ten"), 1)}))}
                                      << 2 << QStringLiteral("CAFE24 방문자 값을 읽을 수 없습니다.");
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesKeepsSalesWithoutVisitorsWhenVisitorsFail()
{
    QFETCH(QList<QByteArray>, visitorsResponses);
    QFETCH(int, visitorsRequestCount);
    QFETCH(QString, causeStart);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = {
        tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(1),
        okResponse(ordersPage(
            {paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("8000.00"))}))};
    responses.append(visitorsResponses);
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^CAFE24 방문자를 받지 못해 .* Cause=") +
                                                          QRegularExpression::escape(causeStart)));
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 19), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 3 + visitorsRequestCount);
    QCOMPARE(days.size(), 2);
    QCOMPARE(days.at(1).m_hourBins.at(10).m_paidProductAmount, 8000.0);
    for (const SageSalesDayDto& day : std::as_const(days)) {
        QVERIFY(!day.m_isVisitorsProvided);
        QCOMPARE(daySum(day).m_visitors, 0.0);
    }
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesKeepsReceivedOrdersWhenFewerThanCount()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QJsonObject paid =
        paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("8000.00"));
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(2),
                    okResponse(ordersPage({paid, paid})), okResponse(visitorsPage({}))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 4);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 8000.0);
    QCOMPARE(dataCheckLogLinesWithoutTime(dataCheckLog),
             QStringList({QStringLiteral("CAFE24 | Range=2026-10-20 ~ 2026-10-20 | 주문 수 조회보다 받은 주문이 적음 — "
                                         "받은 주문만 셈 | orders/count=2 received=1")}));
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesKeepsCompletedLineWithZeroClaimAndWritesDataCheckLog()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QJsonObject canceledItem =
        withValue(orderItem(QStringLiteral("30000.00"), 1, QStringLiteral("C40"), 0), QStringLiteral("order_item_code"),
                  QStringLiteral("20261025-0000245-01"));
    serveResponses(
        server,
        {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(2),
         okResponse(ordersPage(
             {order(QStringLiteral("20261025-0000245"), QStringLiteral("2026-10-25T08:15:00+09:00"), {canceledItem}),
              paidOrder(QStringLiteral("20261025-0000246"), QStringLiteral("2026-10-25T08:30:00+09:00"),
                        QStringLiteral("9000.00"))})),
         okResponse(visitorsPage({}))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 25), QDate(2026, 10, 25), pastUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(8);
    QCOMPARE(bin.m_productOrders, 2.0);
    QCOMPARE(bin.m_paidProductAmount, 39000.0);
    QCOMPARE(bin.m_refundedProductAmount, 0.0);
    QCOMPARE(bin.m_refundedProductOrders, 0.0);
    QCOMPARE(bin.m_shippingFee, 5000.0);
    QCOMPARE(
        dataCheckLogLinesWithoutTime(dataCheckLog),
        QStringList({QStringLiteral("CAFE24 | OrderId=20261025-0000245 ItemCode=20261025-0000245-01 | 완료 상태인데 "
                                    "클레임 수량 0 — 받은 값 그대로(차감 0) | claim_quantity=0 order_status=C40")}));
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesSucceedsWhenDataCheckLogCannotBeWritten()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    const QString blockingFilePath = directory.filePath(QStringLiteral("logs"));
    QFile blockingFile(blockingFilePath);
    QVERIFY(blockingFile.open(QIODevice::WriteOnly));
    blockingFile.close();
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(
        server,
        {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(1),
         okResponse(ordersPage({order(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"),
                                      {orderItem(QStringLiteral("30000.00"), 1, QStringLiteral("C40"), 0)})})),
         okResponse(visitorsPage({}))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(blockingFilePath);
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QTest::ignoreMessage(QtWarningMsg,
                         QRegularExpression(QStringLiteral("^") + QRegularExpression::escape(QStringLiteral(
                                                                      "데이터 확인 기록을 쓰지 못했습니다. "))));
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 30000.0);
    QVERIFY(QFileInfo(blockingFilePath).isFile());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesMarksBadOrderValueInLongPageAsTooLongWithReceivedBodySize()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QByteArray badPage =
        ordersPage({paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("not-a-date"), QStringLiteral("8000.00"))});
    serveResponses(
        server,
        {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(1), okResponse(badPage)},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QVERIFY(!error.m_detail.isEmpty());
    QVERIFY(error.m_serverResponse.isEmpty());
    QVERIFY(QString::fromUtf8(badPage).size() > 300);
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::TooLong);
    QCOMPARE(error.m_serverResponseBytes, std::optional<qint64>(badPage.size()));
    QVERIFY(days.isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesAcceptsMoreOrdersThanCount()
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
        {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(1),
         okResponse(ordersPage(
             {paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:00:00+09:00"), QStringLiteral("8000.00")),
              paidOrder(QStringLiteral("20261020-0000002"), QStringLiteral("2026-10-20T11:00:00+09:00"),
                        QStringLiteral("2000.00"))})),
         okResponse(visitorsPage({}))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 10000.0);
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesFailsWhenOrdersCountCannotBeRead()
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
                    okResponse(QByteArray("{\"count\":\"many\"}")), okResponse(ordersPage({}))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(error.m_cause, QStringLiteral("CAFE24 주문 수 응답을 읽을 수 없습니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Key=count Value=many (string)"));
    QCOMPARE(error.m_serverResponse, QStringLiteral("{\"count\":\"many\"}"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
    QVERIFY(!error.m_serverResponseBytes.has_value());
    QCOMPARE(served.m_connectionCount, 2);
    QVERIFY(days.isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesFailsWhenOrderPlaceSettingIsNotFlag()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString filePath = directory.filePath(QStringLiteral("sageremy.ini"));
    const SageMallSettingsRepository settings(filePath);
    QVERIFY(saveCafe24Keys(settings));
    {
        QSettings settingsFile(filePath, QSettings::IniFormat);
        settingsFile.setValue(QStringLiteral("cafe24_order_places/coupang_included"), QStringLiteral("no"));
        settingsFile.sync();
        QCOMPARE(settingsFile.status(), QSettings::NoError);
    }
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(unusedApiUrl(), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(unusedApiUrl(), unusedAnalyticsApiUrl(), limiter, tokenSource, settings,
                                           dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(error.m_cause, QStringLiteral("설정 파일의 값을 읽을 수 없습니다 (true · 1 · false · 0만 받음)."));
    QCOMPARE(error.m_detail, QStringLiteral("Section=cafe24_order_places Key=coupang_included Value=no"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QCOMPARE(error.m_kind, SageMallErrorKind::Connection);
    QVERIFY(days.isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesRenewsTokenRejectedByVisitorsOnce()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(0),
                    okResponse(ordersPage({})), okResponse(visitorsPage({})), countResponse(0),
                    okResponse(ordersPage({})), unauthorizedResponse(),
                    tokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3")),
                    okResponse(visitorsPage({visitorItem(10, 32)}))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> firstDays;
    QList<SageSalesDayDto> secondDays;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 19), QDate(2026, 10, 19), testUntil()),
                                     notCanceled(), firstDays, error),
             qPrintable(causeThenDetail(error)));
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), secondDays, error),
             qPrintable(causeThenDetail(error)));

    const QByteArray secondVisitorsRequestLine = visitorsRequestLine(QByteArray("2026-10-20"));
    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                countRequestLine(QByteArray("2026-10-19"), QByteArray("2026-10-19")),
                                ordersRequestLine(QByteArray("2026-10-19"), QByteArray("2026-10-19"), 0),
                                visitorsRequestLine(QByteArray("2026-10-19")),
                                countRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20")),
                                ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 0),
                                secondVisitorsRequestLine, SAGE_TEST_TOKEN_REQUEST_LINE, secondVisitorsRequestLine}));
    QVERIFY2(served.m_requests.at(6).contains(bearerHeader(QByteArray("access-1"))),
             served.m_requests.at(6).constData());
    QVERIFY2(served.m_requests.at(7).contains(QByteArray("grant_type=refresh_token&refresh_token=refresh-2")),
             served.m_requests.at(7).constData());
    QVERIFY2(served.m_requests.at(8).contains(bearerHeader(QByteArray("access-2"))),
             served.m_requests.at(8).constData());
    QCOMPARE(settings.credential(SageMall::Cafe24, SAGE_MALL_KEY_REFRESH_TOKEN).value_or(QString()),
             QStringLiteral("refresh-3"));
    QVERIFY(secondDays.at(0).m_isVisitorsProvided);
    QCOMPARE(secondDays.at(0).m_hourBins.at(10).m_visitors, 32.0);
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesEndsWhenCanceledBeforeSecondVisitorsDay()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(0),
                    okResponse(ordersPage({})), okResponse(visitorsPage({visitorItem(9, 30)}))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const std::function<QUrl(const QString& path)> analyticsApiUrl = localAnalyticsApiUrl(server);
    int visitorsUrlCount = 0;
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(
        localApiUrl(server),
        [&analyticsApiUrl, &visitorsUrlCount](const QString& path) {
            ++visitorsUrlCount;
            return analyticsApiUrl(path);
        },
        limiter, tokenSource, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(
        hourlyRequest(QDate(2026, 10, 19), QDate(2026, 10, 20), testUntil()),
        [&visitorsUrlCount]() { return visitorsUrlCount >= 2; }, days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("요청이 취소되었습니다. Mall=cafe24"));
    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                countRequestLine(QByteArray("2026-10-19"), QByteArray("2026-10-20")),
                                ordersRequestLine(QByteArray("2026-10-19"), QByteArray("2026-10-20"), 0),
                                visitorsRequestLine(QByteArray("2026-10-19"))}));
    QVERIFY(days.isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesEndsWhenCanceledBeforeVisitors()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(1),
                    okResponse(ordersPage({paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-10-20T10:21:35+09:00"),
                                                     QStringLiteral("29000.00"))})),
                    okResponse(visitorsPage({}))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const std::function<QUrl(const QString& path)> analyticsApiUrl = localAnalyticsApiUrl(server);
    bool isVisitorsUrlBuilt = false;
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(
        localApiUrl(server),
        [&analyticsApiUrl, &isVisitorsUrlBuilt](const QString& path) {
            isVisitorsUrlBuilt = true;
            return analyticsApiUrl(path);
        },
        limiter, tokenSource, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(
        hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
        [&isVisitorsUrlBuilt]() { return isVisitorsUrlBuilt; }, days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("요청이 취소되었습니다. Mall=cafe24"));
    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                countRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20")),
                                ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 0)}));
    QVERIFY(days.isEmpty());
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesKeepsSalesWithoutVisitorsWhenFirstVisitorsRangeIsForbidden()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(1),
                    okResponse(ordersPage({paidOrder(SAGE_TEST_ORDER_ID, QStringLiteral("2026-09-02T03:00:00+09:00"),
                                                     QStringLiteral("8000.00"))})),
                    countResponse(0), okResponse(ordersPage({})), forbiddenResponse()},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QTest::ignoreMessage(QtWarningMsg,
                         QRegularExpression(QStringLiteral("^CAFE24 방문자를 받지 못해 .* Date=2026-09-01 "
                                                           "Cause=권한이 없습니다")));
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 9, 1), QDate(2026, 10, 5), pastUntil()), notCanceled(),
                                     days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                countRequestLine(QByteArray("2026-09-01"), QByteArray("2026-10-01")),
                                ordersRequestLine(QByteArray("2026-09-01"), QByteArray("2026-10-01"), 0),
                                countRequestLine(QByteArray("2026-10-02"), QByteArray("2026-10-05")),
                                ordersRequestLine(QByteArray("2026-10-02"), QByteArray("2026-10-05"), 0),
                                visitorsRequestLine(QByteArray("2026-09-01"))}));
    QCOMPARE(days.size(), 35);
    QCOMPARE(days.at(1).m_hourBins.at(3).m_paidProductAmount, 8000.0);
    for (const SageSalesDayDto& day : std::as_const(days)) {
        QVERIFY(!day.m_isVisitorsProvided);
        QCOMPARE(daySum(day).m_visitors, 0.0);
    }
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesKeepsSalesWithoutVisitorsWhenVisitorsRejectNewToken()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(0),
                    okResponse(ordersPage({})), unauthorizedResponse()},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QTest::ignoreMessage(QtWarningMsg,
                         QRegularExpression(QStringLiteral("^CAFE24 방문자를 받지 못해 .* Date=2026-10-20 "
                                                           "Cause=키 또는 인증 정보가 올바르지 않습니다")));
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(requestLines(served),
             QList<QByteArray>({SAGE_TEST_TOKEN_REQUEST_LINE,
                                countRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20")),
                                ordersRequestLine(QByteArray("2026-10-20"), QByteArray("2026-10-20"), 0),
                                visitorsRequestLine(QByteArray("2026-10-20"))}));
    QCOMPARE(days.size(), 1);
    QVERIFY(!days.at(0).m_isVisitorsProvided);
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesFailsWhenVisitorsTokenRenewalNeedsAttention_data()
{
    QTest::addColumn<QByteArray>("renewalResponse");
    QTest::addColumn<bool>("isSettingsReadOnly");
    QTest::addColumn<QString>("expectedErrorStart");

    QTest::newRow("invalid_grant") << httpResponse(QByteArray("400 Bad Request"),
                                                   QByteArray("{\"error\":\"invalid_grant\"}"))
                                   << false
                                   << QStringLiteral("CAFE24 인증이 만료되었습니다. 연결 확인 창에서 다시 인증하세요.");
    QTest::newRow("refresh token not saved") << tokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3"))
                                             << true << QStringLiteral("연동 정보를 저장하지 못했습니다.");
    QTest::newRow("no refresh token")
        << okResponse(QByteArray("{\"access_token\":\"access-2\",\"expires_at\":\"2018-01-08T19:15:21.981\","
                                 "\"issued_at\":\"2018-01-08T17:15:22.083\"}"))
        << false << QStringLiteral("토큰 응답에 refresh_token 값이 없습니다.");
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesFailsWhenVisitorsTokenRenewalNeedsAttention()
{
    QFETCH(QByteArray, renewalResponse);
    QFETCH(bool, isSettingsReadOnly);
    QFETCH(QString, expectedErrorStart);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString settingsPath = directory.filePath(QStringLiteral("sageremy.ini"));
    const SageMallSettingsRepository settings(settingsPath);
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(0),
                    okResponse(ordersPage({})), okResponse(visitorsPage({})), countResponse(0),
                    okResponse(ordersPage({})), unauthorizedResponse(), renewalResponse},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> firstDays;
    SageMallFetchErrorDto error;
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 19), QDate(2026, 10, 19), testUntil()),
                                     notCanceled(), firstDays, error),
             qPrintable(causeThenDetail(error)));
    if (isSettingsReadOnly) {
        QVERIFY(QFile::setPermissions(settingsPath, SAGE_TEST_READ_ONLY_PERMISSIONS));
    }
    QList<SageSalesDayDto> secondDays;

    const bool isFetched = source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                                   notCanceled(), secondDays, error);
    QVERIFY(QFile::setPermissions(settingsPath, QFile::permissions(settingsPath) | SAGE_TEST_WRITE_PERMISSIONS));

    QVERIFY(!isFetched);
    QVERIFY2(error.m_cause.startsWith(expectedErrorStart), qPrintable(causeThenDetail(error)));
    QCOMPARE(error.m_kind, SageMallErrorKind::Connection);
    QVERIFY(secondDays.isEmpty());
    QCOMPARE(served.m_connectionCount, 8);
}

void SageCafe24MallSalesSourceTest::fetchHourlySalesKeepsSalesWithoutVisitorsWhenVisitorsTokenRenewalFails()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCafe24Keys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {tokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), countResponse(0),
                    okResponse(ordersPage({})), okResponse(visitorsPage({})), countResponse(0),
                    okResponse(ordersPage({})), unauthorizedResponse(),
                    httpResponse(QByteArray("500 Internal Server Error"), QByteArray("oops"))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(localApiUrl(server), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(localApiUrl(server), localAnalyticsApiUrl(server), limiter, tokenSource,
                                           settings, dataCheckLog);
    QList<SageSalesDayDto> firstDays;
    QList<SageSalesDayDto> secondDays;
    SageMallFetchErrorDto error;
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 19), QDate(2026, 10, 19), testUntil()),
                                     notCanceled(), firstDays, error),
             qPrintable(causeThenDetail(error)));

    QTest::ignoreMessage(QtWarningMsg,
                         QRegularExpression(QStringLiteral("^CAFE24 방문자를 받지 못해 .* Date=2026-10-20 Cause=") +
                                            QRegularExpression::escape(QStringLiteral("연결 실패 (HTTP 500)"))));
    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), secondDays, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 8);
    QCOMPARE(secondDays.size(), 1);
    QVERIFY(!secondDays.at(0).m_isVisitorsProvided);
}

void SageCafe24MallSalesSourceTest::visitorsCanBeProvided()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(unusedApiUrl(), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(unusedApiUrl(), unusedAnalyticsApiUrl(), limiter, tokenSource, settings,
                                           dataCheckLog);

    QVERIFY(source.canProvideVisitors());
}

void SageCafe24MallSalesSourceTest::allRefundsCanBeDeducted()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource tokenSource(unusedApiUrl(), limiter, settings);
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCafe24MallSalesSource source(unusedApiUrl(), unusedAnalyticsApiUrl(), limiter, tokenSource, settings,
                                           dataCheckLog);

    QVERIFY(source.canDeductAllRefunds());
}

QTEST_GUILESS_MAIN(SageCafe24MallSalesSourceTest)
#include "SageCafe24MallSalesSourceTest.moc"
