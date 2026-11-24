#include "infra/mall/SageCoupangMallSalesSource.h"

#include "SageTestMallSales.h"
#include "SageTestMallServer.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/mall/SageCoupangConnectionChecker.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageMallDataCheckLog.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QMap>
#include <QObject>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>
#include <QTimeZone>
#include <QtTypes>

#include <optional>
#include <utility>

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
using SageTestMallServer::localHost;
using SageTestMallServer::okResponse;
using SageTestMallServer::requestLines;
using SageTestMallServer::SAGE_TEST_UNUSED_HOST;
using SageTestMallServer::SageTestServedRequests;
using SageTestMallServer::serveResponses;

namespace {

const QString SAGE_TEST_SHIPMENT_BOX_ID = QStringLiteral("642538970006401429");
const QList<QByteArray> SAGE_TEST_ORDER_STATUSES = {QByteArray("ACCEPT"),         QByteArray("INSTRUCT"),
                                                    QByteArray("DEPARTURE"),      QByteArray("DELIVERING"),
                                                    QByteArray("FINAL_DELIVERY"), QByteArray("NONE_TRACKING")};
const QByteArray SAGE_TEST_CREATED_AT_ONE_DAY =
    QByteArray("createdAtFrom=2026-10-19%2B09%3A00&createdAtTo=2026-10-20%2B09%3A00");

QJsonObject money(double units, double nanos = 0)
{
    return QJsonObject{{QStringLiteral("currencyCode"), QStringLiteral("KRW")},
                       {QStringLiteral("units"), units},
                       {QStringLiteral("nanos"), nanos}};
}

QJsonObject orderItem(double salesPrice, int shippingCount, int cancelCount, int holdCountForCancel)
{
    return QJsonObject{{QStringLiteral("vendorItemId"), static_cast<qint64>(3000014527)},
                       {QStringLiteral("vendorItemName"), QStringLiteral("상품A")},
                       {QStringLiteral("shippingCount"), shippingCount},
                       {QStringLiteral("salesPrice"), money(salesPrice)},
                       {QStringLiteral("orderPrice"), money(salesPrice * shippingCount)},
                       {QStringLiteral("discountPrice"), QJsonValue(QJsonValue::Null)},
                       {QStringLiteral("cancelCount"), cancelCount},
                       {QStringLiteral("holdCountForCancel"), holdCountForCancel},
                       {QStringLiteral("canceled"), cancelCount + holdCountForCancel >= shippingCount}};
}

QJsonObject orderSheet(const QJsonValue& shipmentBoxId, const QString& paidAt, const QList<QJsonObject>& orderItems)
{
    QJsonArray orderItemArray;
    for (const QJsonObject& item : orderItems) {
        orderItemArray.append(item);
    }
    return QJsonObject{{QStringLiteral("shipmentBoxId"), shipmentBoxId},
                       {QStringLiteral("orderId"), static_cast<qint64>(9100041863244)},
                       {QStringLiteral("orderedAt"), paidAt},
                       {QStringLiteral("paidAt"), paidAt},
                       {QStringLiteral("status"), QStringLiteral("ACCEPT")},
                       {QStringLiteral("shippingPrice"), money(2500)},
                       {QStringLiteral("remotePrice"), QJsonValue(QJsonValue::Null)},
                       {QStringLiteral("orderItems"), orderItemArray}};
}

QJsonObject paidOrderSheet(const QJsonValue& shipmentBoxId, const QString& paidAt, double salesPrice)
{
    return orderSheet(shipmentBoxId, paidAt, {orderItem(salesPrice, 1, 0, 0)});
}

QByteArray orderSheetsPage(const QList<QJsonObject>& orderSheets, const QString& nextToken)
{
    QJsonArray data;
    for (const QJsonObject& sheet : orderSheets) {
        data.append(sheet);
    }
    return QJsonDocument(QJsonObject{{QStringLiteral("code"), 200},
                                     {QStringLiteral("message"), QStringLiteral("OK")},
                                     {QStringLiteral("data"), data},
                                     {QStringLiteral("nextToken"), nextToken}})
        .toJson(QJsonDocument::Compact);
}

bool saveCoupangKeys(const SageMallSettingsRepository& settings)
{
    SageMallFetchErrorDto error;
    return settings.saveCredentials(SageMall::Coupang,
                                    {{SAGE_MALL_KEY_VENDOR_ID, QStringLiteral("A00012345")},
                                     {SAGE_MALL_KEY_ACCESS_KEY, QStringLiteral("access-1")},
                                     {SAGE_MALL_KEY_SECRET_KEY, QStringLiteral("secret-1")}},
                                    error);
}

SageHourlySalesRequest hourlyRequest(const QDate& firstDate, const QDate& lastDate, const QDateTime& until)
{
    SageHourlySalesRequest request;
    request.m_mall = SageMall::Coupang;
    request.m_firstDate = firstDate;
    request.m_lastDate = lastDate;
    request.m_until = until;
    return request;
}

QByteArray ordersRequestLine(const QByteArray& createdAtRange, const QByteArray& status,
                             const QByteArray& nextTokenField)
{
    return QByteArray("GET /v2/providers/openapi/apis/api/v5/vendors/A00012345/ordersheets?") + createdAtRange +
           "&status=" + status + "&maxPerPage=50" + nextTokenField + " HTTP/1.1";
}

QByteArray rocketGrowthRequestLine(const QByteArray& paidDateFrom, const QByteArray& paidDateTo,
                                   const QByteArray& nextTokenField)
{
    return QByteArray("GET /v2/providers/rg_open_api/apis/api/v1/vendors/A00012345/rg/orders?paidDateFrom=") +
           paidDateFrom + "&paidDateTo=" + paidDateTo + nextTokenField + " HTTP/1.1";
}

QJsonObject rocketGrowthItem(qint64 vendorItemId, int salesQuantity, const QString& unitSalesPrice)
{
    return QJsonObject{{QStringLiteral("vendorItemId"), vendorItemId},
                       {QStringLiteral("productName"), QStringLiteral("상품B")},
                       {QStringLiteral("salesQuantity"), salesQuantity},
                       {QStringLiteral("unitSalesPrice"), unitSalesPrice},
                       {QStringLiteral("currency"), QStringLiteral("KRW")}};
}

QJsonObject rocketGrowthOrder(qint64 orderId, const QDateTime& paidAt, const QList<QJsonObject>& orderItems)
{
    QJsonArray orderItemArray;
    for (const QJsonObject& item : orderItems) {
        orderItemArray.append(item);
    }
    return QJsonObject{{QStringLiteral("orderId"), orderId},
                       {QStringLiteral("vendorId"), QStringLiteral("A00012345")},
                       {QStringLiteral("paidAt"), paidAt.toMSecsSinceEpoch()},
                       {QStringLiteral("orderItems"), orderItemArray}};
}

QByteArray rocketGrowthPage(const QList<QJsonObject>& orders, const QJsonValue& nextToken)
{
    QJsonArray data;
    for (const QJsonObject& order : orders) {
        data.append(order);
    }
    return QJsonDocument(QJsonObject{{QStringLiteral("code"), 200},
                                     {QStringLiteral("message"), QStringLiteral("SUCCESS")},
                                     {QStringLiteral("data"), data},
                                     {QStringLiteral("nextToken"), nextToken}})
        .toJson(QJsonDocument::Compact);
}

QList<QByteArray> emptyOrderSheetResponses()
{
    return QList<QByteArray>(6, okResponse(orderSheetsPage({}, QString())));
}

bool isRocketGrowthRequest(const QByteArray& request)
{
    return request.contains("/rg/orders?");
}

}

class SageCoupangMallSalesSourceTest : public QObject
{
    Q_OBJECT

private slots:
    void addOrderSheetsSumsOrderItemsOfDocsShapedOrderSheet();
    void addOrderSheetsAddsNanosToUnits();
    void addOrderSheetsAddsRemotePriceToShippingFee();
    void addOrderSheetsDeductsCanceledQuantity_data();
    void addOrderSheetsDeductsCanceledQuantity();
    void addOrderSheetsCountsShipmentBoxOnce();
    void addOrderSheetsSkipsShipmentBoxSeenOnEarlierPage();
    void addOrderSheetsFailsWhenShipmentBoxIdIsMissing_data();
    void addOrderSheetsFailsWhenShipmentBoxIdIsMissing();
    void addOrderSheetsPutsOrderSheetInKstPaidHour();
    void addOrderSheetsSkipsPaidAtOutsideRequestedDays();
    void addOrderSheetsSkipsPaidAtAfterUntil();
    void addOrderSheetsFailsWhenPaidAtCannotBeRead_data();
    void addOrderSheetsFailsWhenPaidAtCannotBeRead();
    void addOrderSheetsFailsWhenAmountCannotBeRead_data();
    void addOrderSheetsFailsWhenAmountCannotBeRead();
    void addOrderSheetsFailsWhenCountCannotBeRead_data();
    void addOrderSheetsFailsWhenCountCannotBeRead();
    void addOrderSheetsKeepsCountOutOfRange_data();
    void addOrderSheetsKeepsCountOutOfRange();
    void addOrderSheetsComputesCanceledCountOverShippingCountAsReceived_data();
    void addOrderSheetsComputesCanceledCountOverShippingCountAsReceived();
    void addOrderSheetsFailsWhenOrderItemsIsMissing();
    void addOrderSheetsFailsWhenDataIsMissing_data();
    void addOrderSheetsFailsWhenDataIsMissing();
    void addOrderSheetsAcceptsEmptyData();
    void addOrderSheetsReadsNextToken();
    void addOrderSheetsKeepsMoneyOutOfRange_data();
    void addOrderSheetsKeepsMoneyOutOfRange();
    void addOrderSheetsKeepsNegativePaymentAmount();
    void addOrderSheetsChecksCurrencyCode_data();
    void addOrderSheetsChecksCurrencyCode();
    void addOrderSheetsFailsWhenRowIsNotObject_data();
    void addOrderSheetsFailsWhenRowIsNotObject();
    void addOrderSheetsFailsWhenResponseCodeIsNotSuccess_data();
    void addOrderSheetsFailsWhenResponseCodeIsNotSuccess();
    void addOrderSheetsAcceptsSuccessResponseCode_data();
    void addOrderSheetsAcceptsSuccessResponseCode();
    void readNextTokenAcceptsTextIntegerNullAndMissing_data();
    void readNextTokenAcceptsTextIntegerNullAndMissing();
    void readNextTokenFailsForOtherValues_data();
    void readNextTokenFailsForOtherValues();
    void salesDayIndexIsNoneForInvalidDate();
    void ordersQueryAsksCreatedDayRangeStatusAndPageSize();
    void ordersQueryAddsNextToken();
    void createdDateRangesStartOneDayBeforeFirstPaidDate();
    void createdDateRangesSplitIntoThirtyOneDays();
    void createdDateRangesAreEmptyWhenLastIsBeforeFirst();
    void fetchHourlySalesFailsWithoutKeys();
    void fetchHourlySalesFailsWithoutUntil();
    void fetchHourlySalesReturnsEmptyDayWithoutRequestRightAfterMidnight();
    void fetchHourlySalesRequestsStatusesAndNextTokenPagesInOrder();
    void fetchHourlySalesSplitsLongRangeIntoCreatedDateRanges();
    void fetchHourlySalesSignsEachRequest();
    void fetchHourlySalesReportsHttpFailure_data();
    void fetchHourlySalesReportsHttpFailure();
    void fetchHourlySalesEndsWhenCanceled();
    void fetchHourlySalesEndsOrderSheetPagesWhenNextTokenRepeats();
    void fetchHourlySalesEndsOrderSheetPagesWhenNextTokenReturnsToEarlierPage();
    void fetchHourlySalesAddsRequestLabelToFormatError();
    void visitorsCannotBeProvided();
    void addRocketGrowthOrdersPutsItemsInKstPaidHour();
    void addRocketGrowthOrdersSkipsPaidAtOutsideRequestedDaysAndAfterUntil();
    void addRocketGrowthOrdersCountsOrderItemOnce();
    void addRocketGrowthOrdersFailsWhenValueCannotBeRead_data();
    void addRocketGrowthOrdersFailsWhenValueCannotBeRead();
    void addRocketGrowthOrdersKeepsValueOutOfRange_data();
    void addRocketGrowthOrdersKeepsValueOutOfRange();
    void addRocketGrowthOrdersSkipsPaidAtOutOfRange_data();
    void addRocketGrowthOrdersSkipsPaidAtOutOfRange();
    void addRocketGrowthOrdersFailsWhenDataIsMissing_data();
    void addRocketGrowthOrdersFailsWhenDataIsMissing();
    void addRocketGrowthOrdersAcceptsEmptyDataAndReadsNextToken();
    void addRocketGrowthOrdersFailsWhenRowIsNotObject_data();
    void addRocketGrowthOrdersFailsWhenRowIsNotObject();
    void addRocketGrowthOrdersFailsWhenResponseCodeIsNotSuccess();
    void rocketGrowthQueryAsksOneMorePaidDay();
    void rocketGrowthQueryAddsNextToken();
    void paidDateRangesKeepRequestsWithinThirtyDays();
    void paidDateRangesAreEmptyWhenLastIsBeforeFirst();
    void fetchHourlySalesAddsRocketGrowthOrdersAfterOrderSheets();
    void fetchHourlySalesAsksRocketGrowthWithinThirtyDayRanges();
    void fetchHourlySalesCountsOrderItemOnceAcrossPaidDateRanges();
    void fetchHourlySalesWaitsOnRocketGrowthLimiterOnlyForRocketGrowth();
    void fetchHourlySalesReportsRocketGrowthHttpFailureAsRocketGrowthError();
    void fetchHourlySalesReportsRocketGrowthFormatErrorAsRocketGrowthError();
    void fetchHourlySalesEndsRocketGrowthPagesWhenNextTokenRepeats();
    void fetchHourlySalesEndsRocketGrowthPagesWhenNextTokenReturnsToEarlierPage();
    void allRefundsCannotBeDeducted();
};

void SageCoupangMallSalesSourceTest::addOrderSheetsSumsOrderItemsOfDocsShapedOrderSheet()
{
    const QJsonObject discountedItem = withValue(orderItem(5000, 1, 0, 0), QStringLiteral("discountPrice"), money(500));
    const QByteArray body =
        orderSheetsPage({orderSheet(SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("2026-10-20T10:20:30.123456+09:00"),
                                    {orderItem(12000, 2, 0, 0), discountedItem})},
                        QString());
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken = QStringLiteral("before");
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(body, testUntil(), seenShipmentBoxIds, days, nextToken,
                                                        dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(10);
    QCOMPARE(bin.m_productOrders, 2.0);
    QCOMPARE(bin.m_paidProductAmount, 28500.0);
    QCOMPARE(bin.m_refundedProductAmount, 0.0);
    QCOMPARE(bin.m_refundedProductOrders, 0.0);
    QCOMPARE(bin.m_shippingFee, 2500.0);
    QCOMPARE(bin.m_visitors, 0.0);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 2.0);
    QVERIFY(nextToken.isEmpty());
    QVERIFY(seenShipmentBoxIds.contains(SAGE_TEST_SHIPMENT_BOX_ID));
}

void SageCoupangMallSalesSourceTest::addOrderSheetsAddsNanosToUnits()
{
    const QJsonObject item =
        withValue(orderItem(12000, 1, 0, 0), QStringLiteral("orderPrice"), money(12000, 250000000));
    const QJsonObject sheet =
        withValue(orderSheet(SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("2026-10-20T11:00:00.000000+09:00"), {item}),
                  QStringLiteral("shippingPrice"), money(2500, 500000000));
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(orderSheetsPage({sheet}, QString()), testUntil(),
                                                        seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(11).m_paidProductAmount, 12000.25);
    QCOMPARE(days.at(0).m_hourBins.at(11).m_shippingFee, 2500.5);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsAddsRemotePriceToShippingFee()
{
    const QJsonObject sheet =
        withValue(paidOrderSheet(SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("2026-10-20T12:00:00.000000+09:00"), 9000),
                  QStringLiteral("remotePrice"), money(3000));
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(orderSheetsPage({sheet}, QString()), testUntil(),
                                                        seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(12).m_paidProductAmount, 9000.0);
    QCOMPARE(days.at(0).m_hourBins.at(12).m_shippingFee, 5500.0);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsDeductsCanceledQuantity_data()
{
    QTest::addColumn<int>("shippingCount");
    QTest::addColumn<int>("cancelCount");
    QTest::addColumn<int>("holdCountForCancel");
    QTest::addColumn<double>("refundedProductAmount");
    QTest::addColumn<double>("refundedProductOrders");

    QTest::newRow("partial cancel") << 3 << 1 << 0 << 9000.0 << 0.0;
    QTest::newRow("hold for cancel") << 3 << 0 << 2 << 18000.0 << 0.0;
    QTest::newRow("cancel and hold whole") << 3 << 1 << 2 << 27000.0 << 1.0;
    QTest::newRow("cancel whole") << 3 << 3 << 0 << 27000.0 << 1.0;
}

void SageCoupangMallSalesSourceTest::addOrderSheetsDeductsCanceledQuantity()
{
    QFETCH(int, shippingCount);
    QFETCH(int, cancelCount);
    QFETCH(int, holdCountForCancel);
    QFETCH(double, refundedProductAmount);
    QFETCH(double, refundedProductOrders);
    const QJsonObject item = withValue(orderItem(10000, shippingCount, cancelCount, holdCountForCancel),
                                       QStringLiteral("discountPrice"), money(3000));
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(
                 orderSheetsPage({orderSheet(SAGE_TEST_SHIPMENT_BOX_ID,
                                             QStringLiteral("2026-10-20T13:00:00.000000+09:00"), {item})},
                                 QString()),
                 testUntil(), seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(13);
    QCOMPARE(bin.m_productOrders, 1.0);
    QCOMPARE(bin.m_paidProductAmount, 27000.0);
    QCOMPARE(bin.m_refundedProductAmount, refundedProductAmount);
    QCOMPARE(bin.m_refundedProductOrders, refundedProductOrders);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsCountsShipmentBoxOnce()
{
    const QByteArray body = orderSheetsPage(
        {paidOrderSheet(QJsonValue(static_cast<qint64>(642538970006401429)),
                        QStringLiteral("2026-10-20T14:00:00.000000+09:00"), 10000),
         paidOrderSheet(SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("2026-10-20T14:00:00.000000+09:00"), 10000),
         paidOrderSheet(QStringLiteral("642538970006401430"), QStringLiteral("2026-10-20T14:05:00.000000+09:00"),
                        7000)},
        QString());
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(body, testUntil(), seenShipmentBoxIds, days, nextToken,
                                                        dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(14).m_productOrders, 2.0);
    QCOMPARE(days.at(0).m_hourBins.at(14).m_paidProductAmount, 17000.0);
    QCOMPARE(days.at(0).m_hourBins.at(14).m_shippingFee, 5000.0);
    QCOMPARE(seenShipmentBoxIds, QSet<QString>({SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("642538970006401430")}));
}

void SageCoupangMallSalesSourceTest::addOrderSheetsSkipsShipmentBoxSeenOnEarlierPage()
{
    QSet<QString> seenShipmentBoxIds{SAGE_TEST_SHIPMENT_BOX_ID};
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(
                 orderSheetsPage({paidOrderSheet(SAGE_TEST_SHIPMENT_BOX_ID,
                                                 QStringLiteral("2026-10-20T09:00:00.000000+09:00"), 10000)},
                                 QString()),
                 testUntil(), seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_productOrders, 0.0);
    QCOMPARE(daySum(days.at(0)).m_shippingFee, 0.0);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenShipmentBoxIdIsMissing_data()
{
    QTest::addColumn<QJsonValue>("shipmentBoxId");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("missing") << QJsonValue(QJsonValue::Undefined) << QStringLiteral(" (missing)");
    QTest::newRow("null") << QJsonValue(QJsonValue::Null) << QStringLiteral(" (null)");
    QTest::newRow("empty") << QJsonValue(QString()) << QStringLiteral(" (string)");
    QTest::newRow("bool") << QJsonValue(true) << QStringLiteral("true (boolean)");
    QTest::newRow("object") << QJsonValue(QJsonObject()) << QStringLiteral(" (object)");
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenShipmentBoxIdIsMissing()
{
    QFETCH(QJsonValue, shipmentBoxId);
    QFETCH(QString, shownValue);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addOrderSheets(
        orderSheetsPage({paidOrderSheet(shipmentBoxId, QStringLiteral("2026-10-20T09:00:00.000000+09:00"), 10000)},
                        QString()),
        testUntil(), seenShipmentBoxIds, days, nextToken, dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("쿠팡 발주서의 배송번호를 읽을 수 없습니다. Key=shipmentBoxId Value=%1").arg(shownValue));
    QCOMPARE(daySum(days.at(0)).m_productOrders, 0.0);
    QVERIFY(seenShipmentBoxIds.isEmpty());
}

void SageCoupangMallSalesSourceTest::addOrderSheetsPutsOrderSheetInKstPaidHour()
{
    const QByteArray body =
        orderSheetsPage({paidOrderSheet(QStringLiteral("1"), QStringLiteral("2026-10-19T15:30:00.000000Z"), 1000),
                         paidOrderSheet(QStringLiteral("2"), QStringLiteral("2026-10-20T00:00:00.000000+09:00"), 2000),
                         paidOrderSheet(QStringLiteral("3"), QStringLiteral("2026-10-19T23:59:59.123456+09:00"), 3000),
                         paidOrderSheet(QStringLiteral("4"), QStringLiteral("2026-10-20T23:59:59.999000+09:00"), 4000)},
                        QString());
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 19), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(body, pastUntil(), seenShipmentBoxIds, days, nextToken,
                                                        dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(1).m_hourBins.at(0).m_paidProductAmount, 3000.0);
    QCOMPARE(days.at(0).m_hourBins.at(23).m_paidProductAmount, 3000.0);
    QCOMPARE(days.at(1).m_hourBins.at(23).m_paidProductAmount, 4000.0);
    QCOMPARE(days.at(1).m_hourBins.at(0).m_productOrders, 2.0);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsSkipsPaidAtOutsideRequestedDays()
{
    const QByteArray body =
        orderSheetsPage({paidOrderSheet(QStringLiteral("1"), QStringLiteral("2026-10-19T23:59:59.000000+09:00"), 1000),
                         paidOrderSheet(QStringLiteral("2"), QStringLiteral("2026-10-20T10:00:00.000000+09:00"), 2000),
                         paidOrderSheet(QStringLiteral("3"), QStringLiteral("2026-10-21T00:00:00.000000+09:00"), 3000)},
                        QString());
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(body, pastUntil(), seenShipmentBoxIds, days, nextToken,
                                                        dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.size(), 1);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 1.0);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, 2000.0);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsSkipsPaidAtAfterUntil()
{
    const QByteArray body =
        orderSheetsPage({paidOrderSheet(QStringLiteral("1"), QStringLiteral("2026-10-19T23:00:00.000000+09:00"), 1000),
                         paidOrderSheet(QStringLiteral("2"), QStringLiteral("2026-10-20T14:32:05.000000+09:00"), 2000),
                         paidOrderSheet(QStringLiteral("3"), QStringLiteral("2026-10-20T14:32:06.000000+09:00"), 3000)},
                        QString());
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 19), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(body, testUntil(), seenShipmentBoxIds, days, nextToken,
                                                        dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(23).m_paidProductAmount, 1000.0);
    QCOMPARE(days.at(1).m_hourBins.at(14).m_paidProductAmount, 2000.0);
    QCOMPARE(daySum(days.at(1)).m_productOrders, 1.0);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenPaidAtCannotBeRead_data()
{
    QTest::addColumn<QJsonValue>("paidAt");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("no offset") << QJsonValue(QStringLiteral("2026-10-20T10:00:00.123456"))
                               << QStringLiteral("2026-10-20T10:00:00.123456 (string)");
    QTest::newRow("not a time") << QJsonValue(QStringLiteral("yesterday")) << QStringLiteral("yesterday (string)");
    QTest::newRow("missing") << QJsonValue(QJsonValue::Undefined) << QStringLiteral(" (missing)");
    QTest::newRow("null") << QJsonValue(QJsonValue::Null) << QStringLiteral(" (null)");
    QTest::newRow("epoch number") << QJsonValue(static_cast<qint64>(1760922000000))
                                  << QStringLiteral("1760922000000 (number)");
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenPaidAtCannotBeRead()
{
    QFETCH(QJsonValue, paidAt);
    QFETCH(QString, shownValue);
    const QJsonObject sheet =
        withValue(paidOrderSheet(SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("2026-10-20T10:00:00.000000+09:00"), 1000),
                  QStringLiteral("paidAt"), paidAt);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addOrderSheets(orderSheetsPage({sheet}, QString()), testUntil(),
                                                        seenShipmentBoxIds, days, nextToken, dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("쿠팡 발주서의 결제 시각을 읽을 수 없습니다. Key=paidAt Value=%1"
                                                    " ShipmentBoxId=642538970006401429")
                                         .arg(shownValue));
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenAmountCannotBeRead_data()
{
    QTest::addColumn<bool>("isOrderItemValue");
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("shownKey");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("order price missing") << true << QStringLiteral("orderPrice") << QJsonValue(QJsonValue::Undefined)
                                         << QStringLiteral("orderPrice") << QStringLiteral(" (missing)");
    QTest::newRow("order price null") << true << QStringLiteral("orderPrice") << QJsonValue(QJsonValue::Null)
                                      << QStringLiteral("orderPrice") << QStringLiteral(" (null)");
    QTest::newRow("order price units text")
        << true << QStringLiteral("orderPrice")
        << QJsonValue(QJsonObject{{QStringLiteral("currencyCode"), QStringLiteral("KRW")},
                                  {QStringLiteral("units"), QStringLiteral("12000")},
                                  {QStringLiteral("nanos"), 0}})
        << QStringLiteral("orderPrice.units") << QStringLiteral("12000 (string)");
    QTest::newRow("order price nanos missing")
        << true << QStringLiteral("orderPrice")
        << QJsonValue(
               QJsonObject{{QStringLiteral("currencyCode"), QStringLiteral("KRW")}, {QStringLiteral("units"), 12000}})
        << QStringLiteral("orderPrice.nanos") << QStringLiteral(" (missing)");
    QTest::newRow("discount price number") << true << QStringLiteral("discountPrice") << QJsonValue(500)
                                           << QStringLiteral("discountPrice") << QStringLiteral("500 (number)");
    QTest::newRow("shipping price null") << false << QStringLiteral("shippingPrice") << QJsonValue(QJsonValue::Null)
                                         << QStringLiteral("shippingPrice") << QStringLiteral(" (null)");
    QTest::newRow("shipping price missing")
        << false << QStringLiteral("shippingPrice") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral("shippingPrice") << QStringLiteral(" (missing)");
    QTest::newRow("remote price text") << false << QStringLiteral("remotePrice") << QJsonValue(QStringLiteral("0"))
                                       << QStringLiteral("remotePrice") << QStringLiteral("0 (string)");
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenAmountCannotBeRead()
{
    QFETCH(bool, isOrderItemValue);
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(QString, shownKey);
    QFETCH(QString, shownValue);
    const QJsonObject item =
        isOrderItemValue ? withValue(orderItem(12000, 1, 0, 0), key, value) : orderItem(12000, 1, 0, 0);
    const QJsonObject sheet =
        orderSheet(SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("2026-10-20T10:00:00.000000+09:00"), {item});
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addOrderSheets(
        orderSheetsPage({isOrderItemValue ? sheet : withValue(sheet, key, value)}, QString()), testUntil(),
        seenShipmentBoxIds, days, nextToken, dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("쿠팡 발주서의 금액을 읽을 수 없습니다. Key=%1 Value=%2 ShipmentBoxId=642538970006401429")
                 .arg(shownKey, shownValue));
    QVERIFY(seenShipmentBoxIds.isEmpty());
}

void SageCoupangMallSalesSourceTest::addOrderSheetsKeepsMoneyOutOfRange_data()
{
    QTest::addColumn<QJsonValue>("units");
    QTest::addColumn<QJsonValue>("nanos");
    QTest::addColumn<double>("expectedPaidProductAmount");
    QTest::addColumn<QStringList>("expectedNotes");

    const QString subject = QStringLiteral("ShipmentBoxId=642538970006401429 | ");
    QTest::newRow("negative units") << QJsonValue(-1) << QJsonValue(0) << -1.0
                                    << QStringList({subject + QStringLiteral("금액이 0보다 작음 — 받은 값 그대로 | "
                                                                             "orderPrice.units=-1"),
                                                    subject + QStringLiteral(
                                                                  "주문 금액에서 할인을 뺀 값이 0보다 작음 — "
                                                                  "계산한 값 그대로 | orderPrice-discountPrice=-1")});
    QTest::newRow("nanos over one unit") << QJsonValue(12000) << QJsonValue(1000000000) << 12001.0
                                         << QStringList({subject + QStringLiteral(
                                                                       "금액의 nanos가 범위 밖 — 받은 값 그대로 더함 | "
                                                                       "orderPrice.nanos=1000000000")});
    QTest::newRow("nanos negative with positive units")
        << QJsonValue(12000) << QJsonValue(-500000000) << 11999.5
        << QStringList({subject + QStringLiteral("금액의 nanos가 범위 밖 — 받은 값 그대로 더함 | "
                                                 "orderPrice.nanos=-500000000")});
}

void SageCoupangMallSalesSourceTest::addOrderSheetsKeepsMoneyOutOfRange()
{
    QFETCH(QJsonValue, units);
    QFETCH(QJsonValue, nanos);
    QFETCH(double, expectedPaidProductAmount);
    QFETCH(QStringList, expectedNotes);
    const QJsonObject price{{QStringLiteral("currencyCode"), QStringLiteral("KRW")},
                            {QStringLiteral("units"), units},
                            {QStringLiteral("nanos"), nanos}};
    const QJsonObject item = withValue(orderItem(12000, 1, 0, 0), QStringLiteral("orderPrice"), price);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(
                 orderSheetsPage({orderSheet(SAGE_TEST_SHIPMENT_BOX_ID,
                                             QStringLiteral("2026-10-20T10:00:00.000000+09:00"), {item})},
                                 QString()),
                 testUntil(), seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_productOrders, 1.0);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, expectedPaidProductAmount);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes), expectedNotes);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsKeepsNegativePaymentAmount()
{
    const QJsonObject item = withValue(orderItem(1000, 1, 0, 0), QStringLiteral("discountPrice"), money(1500));
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(
                 orderSheetsPage({orderSheet(SAGE_TEST_SHIPMENT_BOX_ID,
                                             QStringLiteral("2026-10-20T10:00:00.000000+09:00"), {item})},
                                 QString()),
                 testUntil(), seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_productOrders, 1.0);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, -500.0);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral("ShipmentBoxId=642538970006401429 | 주문 금액에서 할인을 뺀 값이 0보다 작음 — "
                                         "계산한 값 그대로 | orderPrice-discountPrice=-500")}));
}

void SageCoupangMallSalesSourceTest::addOrderSheetsChecksCurrencyCode_data()
{
    QTest::addColumn<QJsonValue>("currencyCode");
    QTest::addColumn<QStringList>("expectedNotes");

    const QString notePrefix =
        QStringLiteral("ShipmentBoxId=642538970006401429 | 통화가 원화(KRW)가 아님 — 받은 금액 그대로 | "
                       "orderPrice.currencyCode=");
    QTest::newRow("KRW") << QJsonValue(QStringLiteral("KRW")) << QStringList();
    QTest::newRow("missing") << QJsonValue(QJsonValue::Undefined) << QStringList();
    QTest::newRow("null") << QJsonValue(QJsonValue::Null) << QStringList();
    QTest::newRow("USD") << QJsonValue(QStringLiteral("USD")) << QStringList({notePrefix + QStringLiteral("USD")});
    QTest::newRow("lowercase krw") << QJsonValue(QStringLiteral("krw"))
                                   << QStringList({notePrefix + QStringLiteral("krw")});
    QTest::newRow("number") << QJsonValue(410) << QStringList({notePrefix + QStringLiteral("410")});
}

void SageCoupangMallSalesSourceTest::addOrderSheetsChecksCurrencyCode()
{
    QFETCH(QJsonValue, currencyCode);
    QFETCH(QStringList, expectedNotes);
    const QJsonObject price = withValue(money(12000), QStringLiteral("currencyCode"), currencyCode);
    const QJsonObject item = withValue(orderItem(12000, 1, 0, 0), QStringLiteral("orderPrice"), price);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(
                 orderSheetsPage({orderSheet(SAGE_TEST_SHIPMENT_BOX_ID,
                                             QStringLiteral("2026-10-20T10:00:00.000000+09:00"), {item})},
                                 QString()),
                 testUntil(), seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 12000.0);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes), expectedNotes);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenRowIsNotObject_data()
{
    QTest::addColumn<bool>("isOrderItem");
    QTest::addColumn<QJsonValue>("row");
    QTest::addColumn<QString>("expectedError");

    QTest::newRow("order sheet number")
        << false << QJsonValue(7)
        << QStringLiteral("쿠팡 발주서 응답의 항목이 객체가 아닙니다. Key=data Index=1 Value=7 (number)");
    QTest::newRow("order sheet null")
        << false << QJsonValue(QJsonValue::Null)
        << QStringLiteral("쿠팡 발주서 응답의 항목이 객체가 아닙니다. Key=data Index=1 Value= (null)");
    QTest::newRow("order sheet array")
        << false << QJsonValue(QJsonArray())
        << QStringLiteral("쿠팡 발주서 응답의 항목이 객체가 아닙니다. Key=data Index=1 Value= (array)");
    QTest::newRow("order item text")
        << true << QJsonValue(QStringLiteral("item"))
        << QStringLiteral("쿠팡 발주서 응답의 항목이 객체가 아닙니다. Key=orderItems Index=1 Value=item (string) "
                          "ShipmentBoxId=642538970006401429");
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenRowIsNotObject()
{
    QFETCH(bool, isOrderItem);
    QFETCH(QJsonValue, row);
    QFETCH(QString, expectedError);
    QJsonObject sheet =
        paidOrderSheet(SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("2026-10-20T10:00:00.000000+09:00"), 1000);
    QJsonArray data{paidOrderSheet(QStringLiteral("1"), QStringLiteral("2026-10-20T09:00:00.000000+09:00"), 500)};
    if (isOrderItem) {
        QJsonArray orderItems = sheet.value(QStringLiteral("orderItems")).toArray();
        orderItems.append(row);
        sheet.insert(QStringLiteral("orderItems"), orderItems);
        data = QJsonArray{sheet};
    } else {
        data.append(row);
    }
    const QByteArray body = QJsonDocument(QJsonObject{{QStringLiteral("code"), 200}, {QStringLiteral("data"), data}})
                                .toJson(QJsonDocument::Compact);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addOrderSheets(body, testUntil(), seenShipmentBoxIds, days, nextToken,
                                                        dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error), expectedError);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenResponseCodeIsNotSuccess_data()
{
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("shownCode");

    QTest::newRow("number 500") << QByteArray(R"({"code":500,"message":"Internal","data":[]})")
                                << QStringLiteral("500 (number)");
    QTest::newRow("text ERROR") << QByteArray(R"({"code":"ERROR","message":"fail","data":[]})")
                                << QStringLiteral("ERROR (string)");
    QTest::newRow("null") << QByteArray(R"({"code":null,"data":[]})") << QStringLiteral(" (null)");
    QTest::newRow("error without data") << QByteArray(R"({"code":400,"message":"bad"})")
                                        << QStringLiteral("400 (number)");
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenResponseCodeIsNotSuccess()
{
    QFETCH(QByteArray, body);
    QFETCH(QString, shownCode);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addOrderSheets(body, testUntil(), seenShipmentBoxIds, days, nextToken,
                                                        dataCheckNotes, error));

    QCOMPARE(error.m_cause, QStringLiteral("쿠팡 응답의 결과 코드가 성공이 아닙니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Key=code Value=%1").arg(shownCode));
    QCOMPARE(error.m_serverResponse, QString::fromUtf8(body));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsAcceptsSuccessResponseCode_data()
{
    QTest::addColumn<QByteArray>("body");

    QTest::newRow("number 200") << QByteArray(R"({"code":200,"message":"OK","data":[]})");
    QTest::newRow("text 200") << QByteArray(R"({"code":"200","message":"OK","data":[]})");
    QTest::newRow("missing") << QByteArray(R"({"data":[]})");
}

void SageCoupangMallSalesSourceTest::addOrderSheetsAcceptsSuccessResponseCode()
{
    QFETCH(QByteArray, body);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(body, testUntil(), seenShipmentBoxIds, days, nextToken,
                                                        dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));
}

void SageCoupangMallSalesSourceTest::readNextTokenAcceptsTextIntegerNullAndMissing_data()
{
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("expectedNextToken");

    QTest::newRow("text") << QByteArray(R"({"nextToken":"abc+1"})") << QStringLiteral("abc+1");
    QTest::newRow("empty text") << QByteArray(R"({"nextToken":""})") << QString();
    QTest::newRow("integer") << QByteArray(R"({"nextToken":2})") << QStringLiteral("2");
    QTest::newRow("large integer") << QByteArray(R"({"nextToken":9100041863244})") << QStringLiteral("9100041863244");
    QTest::newRow("null") << QByteArray(R"({"nextToken":null})") << QString();
    QTest::newRow("missing") << QByteArray(R"({})") << QString();
}

void SageCoupangMallSalesSourceTest::readNextTokenAcceptsTextIntegerNullAndMissing()
{
    QFETCH(QByteArray, body);
    QFETCH(QString, expectedNextToken);
    QString nextToken = QStringLiteral("before");
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::readNextToken(QJsonDocument::fromJson(body).object(), nextToken, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(nextToken, expectedNextToken);
}

void SageCoupangMallSalesSourceTest::readNextTokenFailsForOtherValues_data()
{
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("object") << QByteArray(R"({"nextToken":{"page":2}})") << QStringLiteral(" (object)");
    QTest::newRow("array") << QByteArray(R"({"nextToken":["2"]})") << QStringLiteral(" (array)");
    QTest::newRow("bool") << QByteArray(R"({"nextToken":true})") << QStringLiteral("true (boolean)");
    QTest::newRow("fraction") << QByteArray(R"({"nextToken":2.5})") << QStringLiteral("2.5 (number)");
}

void SageCoupangMallSalesSourceTest::readNextTokenFailsForOtherValues()
{
    QFETCH(QByteArray, body);
    QFETCH(QString, shownValue);
    QString nextToken;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::readNextToken(QJsonDocument::fromJson(body).object(), nextToken, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("쿠팡 응답의 다음 쪽 값을 읽을 수 없습니다. Key=nextToken Value=%1").arg(shownValue));
}

void SageCoupangMallSalesSourceTest::salesDayIndexIsNoneForInvalidDate()
{
    const QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 21));

    QCOMPARE(salesDayIndex(days, QDate()), static_cast<qsizetype>(-1));
    QCOMPARE(salesDayIndex(days, QDate(2026, 10, 21)), static_cast<qsizetype>(1));
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenCountCannotBeRead_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("shownValue");

    QTest::newRow("shipping count missing")
        << QStringLiteral("shippingCount") << QJsonValue(QJsonValue::Undefined) << QStringLiteral(" (missing)");
    QTest::newRow("shipping count text") << QStringLiteral("shippingCount") << QJsonValue(QStringLiteral("2"))
                                         << QStringLiteral("2 (string)");
    QTest::newRow("hold count missing") << QStringLiteral("holdCountForCancel") << QJsonValue(QJsonValue::Undefined)
                                        << QStringLiteral(" (missing)");
    QTest::newRow("hold count bool") << QStringLiteral("holdCountForCancel") << QJsonValue(false)
                                     << QStringLiteral("false (boolean)");
}

void SageCoupangMallSalesSourceTest::addOrderSheetsKeepsCountOutOfRange_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("shownValue");
    QTest::addColumn<double>("expectedRefundedProductAmount");
    QTest::addColumn<double>("expectedRefundedProductOrders");

    QTest::newRow("shipping count zero") << QStringLiteral("shippingCount") << QJsonValue(0) << QStringLiteral("0")
                                         << 0.0 << 1.0;
    QTest::newRow("shipping count fraction")
        << QStringLiteral("shippingCount") << QJsonValue(1.5) << QStringLiteral("1.5") << 0.0 << 0.0;
    QTest::newRow("cancel count negative")
        << QStringLiteral("cancelCount") << QJsonValue(-1) << QStringLiteral("-1") << -12000.0 << 0.0;
    QTest::newRow("cancel count fraction")
        << QStringLiteral("cancelCount") << QJsonValue(0.5) << QStringLiteral("0.5") << 6000.0 << 0.0;
}

void SageCoupangMallSalesSourceTest::addOrderSheetsKeepsCountOutOfRange()
{
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(QString, shownValue);
    QFETCH(double, expectedRefundedProductAmount);
    QFETCH(double, expectedRefundedProductOrders);
    const QJsonObject item = withValue(orderItem(12000, 1, 0, 0), key, value);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(
                 orderSheetsPage({orderSheet(SAGE_TEST_SHIPMENT_BOX_ID,
                                             QStringLiteral("2026-10-20T10:00:00.000000+09:00"), {item})},
                                 QString()),
                 testUntil(), seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto day = daySum(days.at(0));
    QCOMPARE(day.m_productOrders, 1.0);
    QCOMPARE(day.m_paidProductAmount, 12000.0);
    QCOMPARE(day.m_refundedProductAmount, expectedRefundedProductAmount);
    QCOMPARE(day.m_refundedProductOrders, expectedRefundedProductOrders);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral("ShipmentBoxId=642538970006401429 | 수량이 정수가 아니거나 최솟값보다 작음 — "
                                         "받은 값 그대로 | %1=%2")
                              .arg(key, shownValue)}));
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenCountCannotBeRead()
{
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(QString, shownValue);
    const QJsonObject item = withValue(orderItem(12000, 1, 0, 0), key, value);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addOrderSheets(
        orderSheetsPage(
            {orderSheet(SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("2026-10-20T10:00:00.000000+09:00"), {item})},
            QString()),
        testUntil(), seenShipmentBoxIds, days, nextToken, dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("쿠팡 발주서의 수량을 읽을 수 없습니다. Key=%1 Value=%2 ShipmentBoxId=642538970006401429")
                 .arg(key, shownValue));
}

void SageCoupangMallSalesSourceTest::addOrderSheetsComputesCanceledCountOverShippingCountAsReceived_data()
{
    QTest::addColumn<int>("cancelCount");
    QTest::addColumn<int>("holdCountForCancel");

    QTest::newRow("cancel over shipping") << 4 << 0;
    QTest::newRow("cancel and hold over shipping") << 2 << 2;
}

void SageCoupangMallSalesSourceTest::addOrderSheetsComputesCanceledCountOverShippingCountAsReceived()
{
    QFETCH(int, cancelCount);
    QFETCH(int, holdCountForCancel);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(
        SageCoupangMallSalesSource::addOrderSheets(
            orderSheetsPage({orderSheet(SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("2026-10-20T10:00:00.000000+09:00"),
                                        {orderItem(10000, 3, cancelCount, holdCountForCancel)})},
                            QString()),
            testUntil(), seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
        qPrintable(causeThenDetail(error)));

    const SageSalesBinDto day = daySum(days.at(0));
    QCOMPARE(day.m_paidProductAmount, 30000.0);
    QCOMPARE(day.m_refundedProductAmount, 40000.0);
    QCOMPARE(day.m_refundedProductOrders, 1.0);
    QVERIFY(seenShipmentBoxIds.contains(SAGE_TEST_SHIPMENT_BOX_ID));
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral("ShipmentBoxId=642538970006401429 | 취소 수량이 주문 수량보다 많음 — 받은 값 "
                                         "그대로 계산 | cancelCount+holdCountForCancel=4 shippingCount=3")}));
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenOrderItemsIsMissing()
{
    const QJsonObject sheet =
        withValue(paidOrderSheet(SAGE_TEST_SHIPMENT_BOX_ID, QStringLiteral("2026-10-20T10:00:00.000000+09:00"), 1000),
                  QStringLiteral("orderItems"), QJsonValue::Undefined);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addOrderSheets(orderSheetsPage({sheet}, QString()), testUntil(),
                                                        seenShipmentBoxIds, days, nextToken, dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("쿠팡 발주서의 주문 상품 목록을 읽을 수 없습니다. Key=orderItems Value= (missing)"
                            " ShipmentBoxId=642538970006401429"));
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenDataIsMissing_data()
{
    QTest::addColumn<QByteArray>("body");

    QTest::newRow("not json") << QByteArray("<html>busy</html>");
    QTest::newRow("data missing") << QByteArray("{\"code\":200,\"message\":\"OK\"}");
    QTest::newRow("data object") << QByteArray("{\"code\":200,\"message\":\"OK\",\"data\":{}}");
    QTest::newRow("json array") << QByteArray("[{\"data\":[]}]");
}

void SageCoupangMallSalesSourceTest::addOrderSheetsFailsWhenDataIsMissing()
{
    QFETCH(QByteArray, body);
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addOrderSheets(body, testUntil(), seenShipmentBoxIds, days, nextToken,
                                                        dataCheckNotes, error));

    QCOMPARE(error.m_cause, QStringLiteral("쿠팡 발주서 응답을 읽을 수 없습니다."));
    QVERIFY(error.m_detail.isEmpty());
    QCOMPARE(error.m_serverResponse, QString::fromUtf8(body));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsAcceptsEmptyData()
{
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken = QStringLiteral("before");
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(
                 QByteArray("{\"code\":200,\"message\":\"OK\",\"data\":[],\"nextToken\":\"\"}"), testUntil(),
                 seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QVERIFY(nextToken.isEmpty());
    QCOMPARE(daySum(days.at(0)).m_productOrders, 0.0);
    QCOMPARE(days.at(0).m_hourBins.size(), 24);
}

void SageCoupangMallSalesSourceTest::addOrderSheetsReadsNextToken()
{
    QSet<QString> seenShipmentBoxIds;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addOrderSheets(orderSheetsPage({}, QStringLiteral("2")), testUntil(),
                                                        seenShipmentBoxIds, days, nextToken, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(nextToken, QStringLiteral("2"));
}

void SageCoupangMallSalesSourceTest::ordersQueryAsksCreatedDayRangeStatusAndPageSize()
{
    QCOMPARE(SageCoupangMallSalesSource::ordersQuery({QDate(2026, 10, 19), QDate(2026, 10, 20)},
                                                     QStringLiteral("INSTRUCT"), QString()),
             QStringLiteral("createdAtFrom=2026-10-19%2B09%3A00&createdAtTo=2026-10-20%2B09%3A00"
                            "&status=INSTRUCT&maxPerPage=50"));
}

void SageCoupangMallSalesSourceTest::ordersQueryAddsNextToken()
{
    QCOMPARE(SageCoupangMallSalesSource::ordersQuery({QDate(2026, 10, 19), QDate(2026, 10, 20)},
                                                     QStringLiteral("ACCEPT"), QStringLiteral("abc+1")),
             QStringLiteral("createdAtFrom=2026-10-19%2B09%3A00&createdAtTo=2026-10-20%2B09%3A00"
                            "&status=ACCEPT&maxPerPage=50&nextToken=abc%2B1"));
}

void SageCoupangMallSalesSourceTest::createdDateRangesStartOneDayBeforeFirstPaidDate()
{
    const QList<SageCoupangCreatedDateRange> ranges =
        SageCoupangMallSalesSource::createdDateRanges(QDate(2026, 10, 20), QDate(2026, 10, 20));

    QCOMPARE(ranges.size(), 1);
    QCOMPARE(ranges.at(0).m_from, QDate(2026, 10, 19));
    QCOMPARE(ranges.at(0).m_to, QDate(2026, 10, 20));
}

void SageCoupangMallSalesSourceTest::createdDateRangesSplitIntoThirtyOneDays()
{
    const QList<SageCoupangCreatedDateRange> ranges =
        SageCoupangMallSalesSource::createdDateRanges(QDate(2026, 1, 2), QDate(2026, 3, 5));

    QCOMPARE(ranges.size(), 3);
    QCOMPARE(ranges.at(0).m_from, QDate(2026, 1, 1));
    QCOMPARE(ranges.at(0).m_to, QDate(2026, 1, 31));
    QCOMPARE(ranges.at(1).m_from, QDate(2026, 2, 1));
    QCOMPARE(ranges.at(1).m_to, QDate(2026, 3, 3));
    QCOMPARE(ranges.at(2).m_from, QDate(2026, 3, 4));
    QCOMPARE(ranges.at(2).m_to, QDate(2026, 3, 5));
    for (const SageCoupangCreatedDateRange& range : ranges) {
        QVERIFY(range.m_from.daysTo(range.m_to) < 31);
    }
}

void SageCoupangMallSalesSourceTest::createdDateRangesAreEmptyWhenLastIsBeforeFirst()
{
    QVERIFY(SageCoupangMallSalesSource::createdDateRanges(QDate(2026, 10, 20), QDate(2026, 10, 19)).isEmpty());
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesFailsWithoutKeys()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(SAGE_TEST_UNUSED_HOST, limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("연동 정보가 없는 쇼핑몰입니다. Mall=coupang"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QVERIFY(days.isEmpty());
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesFailsWithoutUntil()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(SAGE_TEST_UNUSED_HOST, limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), QDateTime()),
                                     notCanceled(), days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("받을 끝 시각이 없습니다. Mall=coupang"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QVERIFY(days.isEmpty());
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesReturnsEmptyDayWithoutRequestRightAfterMidnight()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(SAGE_TEST_UNUSED_HOST, limiter, limiter, settings, dataCheckLog);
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
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesRequestsStatusesAndNextTokenPagesInOrder()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(
        server,
        {okResponse(orderSheetsPage(
             {paidOrderSheet(QStringLiteral("1"), QStringLiteral("2026-10-20T10:20:30.000000+09:00"), 12000)},
             QStringLiteral("page-2"))),
         okResponse(orderSheetsPage(
             {paidOrderSheet(QStringLiteral("2"), QStringLiteral("2026-10-19T23:10:00.000000+09:00"), 5000)},
             QString())),
         okResponse(orderSheetsPage(
             {paidOrderSheet(QStringLiteral("3"), QStringLiteral("2026-10-20T10:50:00.000000+09:00"), 3000),
              paidOrderSheet(QStringLiteral("4"), QStringLiteral("2026-10-20T13:05:00.000000+09:00"), 7000)},
             QString())),
         okResponse(orderSheetsPage({}, QString()))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QList<QByteArray> expectedLines = {
        ordersRequestLine(SAGE_TEST_CREATED_AT_ONE_DAY, QByteArray("ACCEPT"), QByteArray()),
        ordersRequestLine(SAGE_TEST_CREATED_AT_ONE_DAY, QByteArray("ACCEPT"), QByteArray("&nextToken=page-2"))};
    const QList<QByteArray> statusesAfterAccept = SAGE_TEST_ORDER_STATUSES.mid(1);
    for (const QByteArray& status : statusesAfterAccept) {
        expectedLines.append(ordersRequestLine(SAGE_TEST_CREATED_AT_ONE_DAY, status, QByteArray()));
    }
    expectedLines.append(rocketGrowthRequestLine(QByteArray("20261020"), QByteArray("20261021"), QByteArray()));
    QCOMPARE(requestLines(served), expectedLines);
    QCOMPARE(days.size(), 1);
    QCOMPARE(days.at(0).m_date, QDate(2026, 10, 20));
    QCOMPARE(days.at(0).m_hourBins.size(), 24);
    QVERIFY(!days.at(0).m_isVisitorsProvided);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_productOrders, 2.0);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, 15000.0);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_shippingFee, 5000.0);
    QCOMPARE(days.at(0).m_hourBins.at(13).m_paidProductAmount, 7000.0);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 3.0);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 22000.0);
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesSplitsLongRangeIntoCreatedDateRanges()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(orderSheetsPage({}, QString()))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 9, 1), QDate(2026, 10, 5), pastUntil()), notCanceled(),
                                     days, error),
             qPrintable(causeThenDetail(error)));

    QList<QByteArray> expectedLines;
    for (const QByteArray& createdAtRange :
         {QByteArray("createdAtFrom=2026-08-31%2B09%3A00&createdAtTo=2026-09-30%2B09%3A00"),
          QByteArray("createdAtFrom=2026-10-01%2B09%3A00&createdAtTo=2026-10-05%2B09%3A00")}) {
        for (const QByteArray& status : SAGE_TEST_ORDER_STATUSES) {
            expectedLines.append(ordersRequestLine(createdAtRange, status, QByteArray()));
        }
    }
    expectedLines.append(rocketGrowthRequestLine(QByteArray("20260901"), QByteArray("20260930"), QByteArray()));
    expectedLines.append(rocketGrowthRequestLine(QByteArray("20260930"), QByteArray("20261006"), QByteArray()));
    QCOMPARE(requestLines(served), expectedLines);
    QCOMPARE(days.size(), 35);
    QCOMPARE(days.constFirst().m_date, QDate(2026, 9, 1));
    QCOMPARE(days.constLast().m_date, QDate(2026, 10, 5));
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesSignsEachRequest()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(orderSheetsPage({}, QString()))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    static thread_local const QRegularExpression authorizationPattern(
        QStringLiteral("\r\nAuthorization: (CEA algorithm=HmacSHA256, access-key=access-1, "
                       "signed-date=([0-9]{6}T[0-9]{6}Z), signature=[0-9a-f]{64})\r\n"));
    static thread_local const QRegularExpression requestLinePattern(
        QStringLiteral("^GET ([^? ]+)[?]([^ ]+) HTTP/1[.]1\r\n"));
    QCOMPARE(served.m_requests.size(), 7);
    for (const QByteArray& request : std::as_const(served.m_requests)) {
        const QString requestText = QString::fromLatin1(request);
        const QRegularExpressionMatch authorization = authorizationPattern.match(requestText);
        const QRegularExpressionMatch requestLine = requestLinePattern.match(requestText);
        QVERIFY2(authorization.hasMatch(), request.constData());
        QVERIFY2(requestLine.hasMatch(), request.constData());
        QCOMPARE(SageCoupangConnectionChecker::authorization(QStringLiteral("access-1"), QStringLiteral("secret-1"),
                                                             authorization.captured(2), requestLine.captured(1),
                                                             requestLine.captured(2)),
                 authorization.captured(1).toLatin1());
        QVERIFY2(request.contains("\r\nX-Requested-By: A00012345\r\n"), request.constData());
    }
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesReportsHttpFailure_data()
{
    QTest::addColumn<QByteArray>("statusLine");
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("expectedCause");
    QTest::addColumn<QString>("expectedServerResponse");
    QTest::addColumn<int>("connectionCount");

    QTest::newRow("unauthorized") << QByteArray("401 Unauthorized")
                                  << QByteArray("{\"code\":401,\"message\":\"Invalid signature\"}")
                                  << QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.")
                                  << QStringLiteral("{\"code\":401,\"message\":\"Invalid signature\"}") << 2;
    QTest::newRow("bad request") << QByteArray("400 Bad Request")
                                 << QByteArray("{\"code\":400,\"message\":\"startTime/endTime not valid\"}")
                                 << QStringLiteral("요청을 서버가 거부했습니다 (HTTP 400)")
                                 << QStringLiteral("{\"code\":400,\"message\":\"startTime/endTime not valid\"}") << 2;
    QTest::newRow("server error retried once") << QByteArray("500 Internal Server Error") << QByteArray("oops")
                                               << QStringLiteral("연결 실패 (HTTP 500)") << QStringLiteral("oops") << 3;
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesReportsHttpFailure()
{
    QFETCH(QByteArray, statusLine);
    QFETCH(QByteArray, body);
    QFETCH(QString, expectedCause);
    QFETCH(QString, expectedServerResponse);
    QFETCH(int, connectionCount);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(orderSheetsPage({}, QStringLiteral("page-2"))), httpResponse(statusLine, body)},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(causeThenDetail(error), expectedCause);
    QCOMPARE(error.m_request,
             QStringLiteral("발주서 status=ACCEPT createdAtFrom=2026-10-19 createdAtTo=2026-10-20 · 2쪽"));
    QCOMPARE(error.m_serverResponse, expectedServerResponse);
    QCOMPARE(error.m_serverResponseState, expectedServerResponse.isEmpty() ? SageMallServerResponseState::Missing
                                                                           : SageMallServerResponseState::Raw);
    QCOMPARE(error.m_kind, SageMallErrorKind::Connection);
    QCOMPARE(served.m_connectionCount, connectionCount);
    QVERIFY(days.isEmpty());
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesEndsWhenCanceled()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(orderSheetsPage({}, QStringLiteral("page-2")))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(
        hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
        [&served]() { return served.m_connectionCount >= 1; }, days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("요청이 취소되었습니다. Mall=coupang"));
    QCOMPARE(served.m_connectionCount, 1);
    QVERIFY(days.isEmpty());
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesEndsOrderSheetPagesWhenNextTokenRepeats()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = {
        okResponse(orderSheetsPage({}, QStringLiteral("page-2"))),
        okResponse(orderSheetsPage(
            {paidOrderSheet(QStringLiteral("55"), QStringLiteral("2026-10-20T10:00:00.000000+09:00"), 7000)},
            QStringLiteral("page-2")))};
    responses.append(QList<QByteArray>(5, okResponse(orderSheetsPage({}, QString()))));
    responses.append(okResponse(rocketGrowthPage({}, QJsonValue(QJsonValue::Null))));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 8);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, 7000.0);
    QCOMPARE(
        dataCheckLogLinesWithoutTime(dataCheckLog),
        QStringList({QStringLiteral("COUPANG | 발주서 status=ACCEPT createdAtFrom=2026-10-19 createdAtTo=2026-10-20 "
                                    "· 2쪽 | 다음 쪽 값을 이번 조회에서 이미 보냄 — 이 조회의 쪽 넘김을 끝내고 "
                                    "받은 것은 그대로 | nextToken=page-2")}));
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesEndsOrderSheetPagesWhenNextTokenReturnsToEarlierPage()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = {okResponse(orderSheetsPage({}, QStringLiteral("page-2"))),
                                   okResponse(orderSheetsPage({}, QStringLiteral("page-3"))),
                                   okResponse(orderSheetsPage({}, QStringLiteral("page-2")))};
    responses.append(QList<QByteArray>(5, okResponse(orderSheetsPage({}, QString()))));
    responses.append(okResponse(rocketGrowthPage({}, QJsonValue(QJsonValue::Null))));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 9);
    QCOMPARE(
        dataCheckLogLinesWithoutTime(dataCheckLog),
        QStringList({QStringLiteral("COUPANG | 발주서 status=ACCEPT createdAtFrom=2026-10-19 createdAtTo=2026-10-20 "
                                    "· 3쪽 | 다음 쪽 값을 이번 조회에서 이미 보냄 — 이 조회의 쪽 넘김을 끝내고 "
                                    "받은 것은 그대로 | nextToken=page-2")}));
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesAddsRequestLabelToFormatError()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QJsonObject item = withValue(orderItem(12000, 1, 0, 0), QStringLiteral("shippingCount"), QStringLiteral("1"));
    const QByteArray badPage = orderSheetsPage(
        {orderSheet(QStringLiteral("77"), QStringLiteral("2026-10-20T10:00:00.000000+09:00"), {item})}, QString());
    serveResponses(server, {okResponse(orderSheetsPage({}, QString())), okResponse(badPage)}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;
    error.m_kind = SageMallErrorKind::RocketGrowth;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(error.m_cause, QStringLiteral("쿠팡 발주서의 수량을 읽을 수 없습니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Key=shippingCount Value=1 (string) ShipmentBoxId=77"));
    QCOMPARE(error.m_request,
             QStringLiteral("발주서 status=INSTRUCT createdAtFrom=2026-10-19 createdAtTo=2026-10-20 · 1쪽"));
    QVERIFY(error.m_serverResponse.isEmpty());
    QVERIFY(QString::fromUtf8(badPage).size() > 300);
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::TooLong);
    QCOMPARE(error.m_serverResponseBytes, std::optional<qint64>(badPage.size()));
    QCOMPARE(error.m_kind, SageMallErrorKind::Connection);
    QVERIFY(days.isEmpty());
}

void SageCoupangMallSalesSourceTest::visitorsCannotBeProvided()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(SAGE_TEST_UNUSED_HOST, limiter, limiter, settings, dataCheckLog);

    QVERIFY(!source.canProvideVisitors());
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersPutsItemsInKstPaidHour()
{
    const QByteArray body =
        rocketGrowthPage({rocketGrowthOrder(31000000001, kstDateTime(QDate(2026, 10, 20), QTime(10, 20, 30)),
                                            {rocketGrowthItem(70001, 2, QStringLiteral("27800")),
                                             rocketGrowthItem(70002, 1, QStringLiteral("5000"))}),
                          rocketGrowthOrder(31000000002, QDateTime(QDate(2026, 10, 19), QTime(15, 30), QTimeZone::UTC),
                                            {rocketGrowthItem(70001, 1, QStringLiteral("27800"))})},
                         QJsonValue(QJsonValue::Null));
    QSet<QString> seenOrderItemKeys;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken = QStringLiteral("before");
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addRocketGrowthOrders(body, testUntil(), seenOrderItemKeys, days, nextToken,
                                                               dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    const SageSalesBinDto& bin = days.at(0).m_hourBins.at(10);
    QCOMPARE(bin.m_productOrders, 2.0);
    QCOMPARE(bin.m_paidProductAmount, 60600.0);
    QCOMPARE(bin.m_refundedProductAmount, 0.0);
    QCOMPARE(bin.m_refundedProductOrders, 0.0);
    QCOMPARE(bin.m_shippingFee, 0.0);
    QCOMPARE(days.at(0).m_hourBins.at(0).m_paidProductAmount, 27800.0);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 3.0);
    QVERIFY(nextToken.isEmpty());
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersSkipsPaidAtOutsideRequestedDaysAndAfterUntil()
{
    const QByteArray body = rocketGrowthPage({rocketGrowthOrder(1, kstDateTime(QDate(2026, 10, 18), QTime(23, 59, 59)),
                                                                {rocketGrowthItem(1, 1, QStringLiteral("1000"))}),
                                              rocketGrowthOrder(2, kstDateTime(QDate(2026, 10, 19), QTime(0, 0)),
                                                                {rocketGrowthItem(1, 1, QStringLiteral("2000"))}),
                                              rocketGrowthOrder(3, kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5)),
                                                                {rocketGrowthItem(1, 1, QStringLiteral("3000"))}),
                                              rocketGrowthOrder(4, kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 6)),
                                                                {rocketGrowthItem(1, 1, QStringLiteral("4000"))}),
                                              rocketGrowthOrder(5, kstDateTime(QDate(2026, 10, 21), QTime(0, 0)),
                                                                {rocketGrowthItem(1, 1, QStringLiteral("5000"))})},
                                             QString());
    QSet<QString> seenOrderItemKeys;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 19), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addRocketGrowthOrders(body, testUntil(), seenOrderItemKeys, days, nextToken,
                                                               dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 2000.0);
    QCOMPARE(daySum(days.at(1)).m_paidProductAmount, 3000.0);
    QCOMPARE(days.at(1).m_hourBins.at(14).m_productOrders, 1.0);
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersCountsOrderItemOnce()
{
    const QJsonObject order = rocketGrowthOrder(
        31000000001, kstDateTime(QDate(2026, 10, 20), QTime(9, 0)),
        {rocketGrowthItem(70001, 1, QStringLiteral("10000")), rocketGrowthItem(70002, 1, QStringLiteral("3000"))});
    QSet<QString> seenOrderItemKeys{QStringLiteral("31000000001/70002")};
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addRocketGrowthOrders(rocketGrowthPage({order, order}, QString()), testUntil(),
                                                               seenOrderItemKeys, days, nextToken, dataCheckNotes,
                                                               error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_productOrders, 1.0);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 10000.0);
    QCOMPARE(seenOrderItemKeys,
             QSet<QString>({QStringLiteral("31000000001/70001"), QStringLiteral("31000000001/70002")}));
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersFailsWhenValueCannotBeRead_data()
{
    QTest::addColumn<bool>("isOrderItemValue");
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("expectedError");

    const QString orderSuffix = QStringLiteral(" OrderId=31000000001");
    QTest::newRow("order id missing")
        << false << QStringLiteral("orderId") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral("쿠팡 로켓그로스 주문 값을 읽을 수 없습니다. Key=orderId Value= (missing)");
    QTest::newRow("order id bool")
        << false << QStringLiteral("orderId") << QJsonValue(true)
        << QStringLiteral("쿠팡 로켓그로스 주문 값을 읽을 수 없습니다. Key=orderId Value=true (boolean)");
    QTest::newRow("paid at text")
        << false << QStringLiteral("paidAt") << QJsonValue(QStringLiteral("2026-10-20T10:00:00"))
        << QStringLiteral(
               "쿠팡 로켓그로스 주문의 결제 시각을 읽을 수 없습니다. Key=paidAt Value=2026-10-20T10:00:00 (string)") +
               orderSuffix;
    QTest::newRow("paid at missing")
        << false << QStringLiteral("paidAt") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral("쿠팡 로켓그로스 주문의 결제 시각을 읽을 수 없습니다. Key=paidAt Value= (missing)") +
               orderSuffix;
    QTest::newRow("paid at fraction")
        << false << QStringLiteral("paidAt") << QJsonValue(1760922000000.5)
        << QStringLiteral(
               "쿠팡 로켓그로스 주문의 결제 시각을 읽을 수 없습니다. Key=paidAt Value=1760922000000.5 (number)") +
               orderSuffix;
    QTest::newRow("paid at bool")
        << false << QStringLiteral("paidAt") << QJsonValue(true)
        << QStringLiteral("쿠팡 로켓그로스 주문의 결제 시각을 읽을 수 없습니다. Key=paidAt Value=true (boolean)") +
               orderSuffix;
    QTest::newRow("order items missing")
        << false << QStringLiteral("orderItems") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral("쿠팡 로켓그로스 주문의 주문 상품 목록을 읽을 수 없습니다. Key=orderItems Value= (missing)") +
               orderSuffix;
    QTest::newRow("vendor item id null")
        << true << QStringLiteral("vendorItemId") << QJsonValue(QJsonValue::Null)
        << QStringLiteral("쿠팡 로켓그로스 주문 값을 읽을 수 없습니다. Key=vendorItemId Value= (null)") + orderSuffix;
    QTest::newRow("vendor item id bool")
        << true << QStringLiteral("vendorItemId") << QJsonValue(false)
        << QStringLiteral("쿠팡 로켓그로스 주문 값을 읽을 수 없습니다. Key=vendorItemId Value=false (boolean)") +
               orderSuffix;
    QTest::newRow("sales quantity text")
        << true << QStringLiteral("salesQuantity") << QJsonValue(QStringLiteral("2"))
        << QStringLiteral("쿠팡 로켓그로스 주문의 수량을 읽을 수 없습니다. Key=salesQuantity Value=2 (string)") +
               orderSuffix;
    QTest::newRow("unit price number")
        << true << QStringLiteral("unitSalesPrice") << QJsonValue(27800)
        << QStringLiteral("쿠팡 로켓그로스 주문의 금액을 읽을 수 없습니다. Key=unitSalesPrice Value=27800 (number)") +
               orderSuffix;
    QTest::newRow("unit price not number")
        << true << QStringLiteral("unitSalesPrice") << QJsonValue(QStringLiteral("27,800"))
        << QStringLiteral("쿠팡 로켓그로스 주문의 금액을 읽을 수 없습니다. Key=unitSalesPrice Value=27,800 (string)") +
               orderSuffix;
    QTest::newRow("unit price nan")
        << true << QStringLiteral("unitSalesPrice") << QJsonValue(QStringLiteral("nan"))
        << QStringLiteral("쿠팡 로켓그로스 주문의 금액을 읽을 수 없습니다. Key=unitSalesPrice Value=nan (string)") +
               orderSuffix;
    QTest::newRow("unit price inf")
        << true << QStringLiteral("unitSalesPrice") << QJsonValue(QStringLiteral("inf"))
        << QStringLiteral("쿠팡 로켓그로스 주문의 금액을 읽을 수 없습니다. Key=unitSalesPrice Value=inf (string)") +
               orderSuffix;
    QTest::newRow("unit price missing")
        << true << QStringLiteral("unitSalesPrice") << QJsonValue(QJsonValue::Undefined)
        << QStringLiteral("쿠팡 로켓그로스 주문의 금액을 읽을 수 없습니다. Key=unitSalesPrice Value= (missing)") +
               orderSuffix;
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersFailsWhenValueCannotBeRead()
{
    QFETCH(bool, isOrderItemValue);
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(QString, expectedError);
    const QJsonObject item = rocketGrowthItem(70001, 1, QStringLiteral("27800"));
    const QJsonObject order = rocketGrowthOrder(31000000001, kstDateTime(QDate(2026, 10, 20), QTime(10, 0)),
                                                {isOrderItemValue ? withValue(item, key, value) : item});
    QSet<QString> seenOrderItemKeys;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addRocketGrowthOrders(
        rocketGrowthPage({isOrderItemValue ? order : withValue(order, key, value)}, QString()), testUntil(),
        seenOrderItemKeys, days, nextToken, dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error), expectedError);
    QVERIFY(seenOrderItemKeys.isEmpty());
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersKeepsValueOutOfRange_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<double>("expectedPaidProductAmount");
    QTest::addColumn<QString>("expectedNote");

    const QString subject = QStringLiteral("OrderId=31000000001 | ");
    QTest::newRow("sales quantity zero")
        << QStringLiteral("salesQuantity") << QJsonValue(0) << 0.0
        << subject + QStringLiteral("수량이 정수가 아니거나 최솟값보다 작음 — 받은 값 그대로 | salesQuantity=0");
    QTest::newRow("sales quantity fraction")
        << QStringLiteral("salesQuantity") << QJsonValue(1.5) << 41700.0
        << subject + QStringLiteral("수량이 정수가 아니거나 최솟값보다 작음 — 받은 값 그대로 | salesQuantity=1.5");
    QTest::newRow("unit price negative") << QStringLiteral("unitSalesPrice") << QJsonValue(QStringLiteral("-100"))
                                         << -100.0
                                         << subject + QStringLiteral(
                                                          "금액이 0보다 작음 — 받은 값 그대로 | unitSalesPrice=-100");
    QTest::newRow("currency USD") << QStringLiteral("currency") << QJsonValue(QStringLiteral("USD")) << 27800.0
                                  << subject +
                                         QStringLiteral("통화가 원화(KRW)가 아님 — 받은 금액 그대로 | currency=USD");
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersKeepsValueOutOfRange()
{
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(double, expectedPaidProductAmount);
    QFETCH(QString, expectedNote);
    const QJsonObject item = withValue(rocketGrowthItem(70001, 1, QStringLiteral("27800")), key, value);
    QSet<QString> seenOrderItemKeys;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(
        SageCoupangMallSalesSource::addRocketGrowthOrders(
            rocketGrowthPage({rocketGrowthOrder(31000000001, kstDateTime(QDate(2026, 10, 20), QTime(10, 0)), {item})},
                             QString()),
            testUntil(), seenOrderItemKeys, days, nextToken, dataCheckNotes, error),
        qPrintable(causeThenDetail(error)));

    QCOMPARE(days.at(0).m_hourBins.at(10).m_productOrders, 1.0);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, expectedPaidProductAmount);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes), QStringList({expectedNote}));
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersSkipsPaidAtOutOfRange_data()
{
    QTest::addColumn<QJsonValue>("paidAt");
    QTest::addColumn<QString>("shownPaidAt");

    QTest::newRow("negative") << QJsonValue(-1) << QStringLiteral("-1");
    QTest::newRow("over qint64") << QJsonValue(1e19) << QStringLiteral("1e+19");
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersSkipsPaidAtOutOfRange()
{
    QFETCH(QJsonValue, paidAt);
    QFETCH(QString, shownPaidAt);
    const QJsonObject order = withValue(rocketGrowthOrder(31000000001, kstDateTime(QDate(2026, 10, 20), QTime(10, 0)),
                                                          {rocketGrowthItem(70001, 1, QStringLiteral("27800"))}),
                                        QStringLiteral("paidAt"), paidAt);
    QSet<QString> seenOrderItemKeys;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addRocketGrowthOrders(rocketGrowthPage({order}, QString()), testUntil(),
                                                               seenOrderItemKeys, days, nextToken, dataCheckNotes,
                                                               error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(daySum(days.at(0)).m_productOrders, 0.0);
    QVERIFY(seenOrderItemKeys.isEmpty());
    QCOMPARE(
        dataCheckNoteTexts(dataCheckNotes),
        QStringList({QStringLiteral("OrderId=31000000001 | 결제 시각이 날짜로 바꿀 수 있는 범위 밖 — 넣을 날이 없어 "
                                    "이 주문을 건너뜀 | paidAt=%1")
                         .arg(shownPaidAt)}));
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersFailsWhenDataIsMissing_data()
{
    QTest::addColumn<QByteArray>("body");

    QTest::newRow("not json") << QByteArray("<html>busy</html>");
    QTest::newRow("data missing") << QByteArray("{\"code\":200,\"message\":\"SUCCESS\"}");
    QTest::newRow("data null") << QByteArray("{\"code\":200,\"data\":null}");
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersFailsWhenDataIsMissing()
{
    QFETCH(QByteArray, body);
    QSet<QString> seenOrderItemKeys;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addRocketGrowthOrders(body, testUntil(), seenOrderItemKeys, days, nextToken,
                                                               dataCheckNotes, error));

    QCOMPARE(error.m_cause, QStringLiteral("쿠팡 로켓그로스 주문 응답을 읽을 수 없습니다."));
    QVERIFY(error.m_detail.isEmpty());
    QCOMPARE(error.m_serverResponse, QString::fromUtf8(body));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersAcceptsEmptyDataAndReadsNextToken()
{
    QSet<QString> seenOrderItemKeys;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageCoupangMallSalesSource::addRocketGrowthOrders(rocketGrowthPage({}, QStringLiteral("rg-2")),
                                                               testUntil(), seenOrderItemKeys, days, nextToken,
                                                               dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(nextToken, QStringLiteral("rg-2"));
    QCOMPARE(daySum(days.at(0)).m_productOrders, 0.0);
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersFailsWhenRowIsNotObject_data()
{
    QTest::addColumn<bool>("isOrderItem");
    QTest::addColumn<QJsonValue>("row");
    QTest::addColumn<QString>("expectedError");

    QTest::newRow("order text") << false << QJsonValue(QStringLiteral("order"))
                                << QStringLiteral("쿠팡 로켓그로스 주문 응답의 항목이 객체가 아닙니다. "
                                                  "Key=data Index=1 Value=order (string)");
    QTest::newRow("order item number")
        << true << QJsonValue(3)
        << QStringLiteral("쿠팡 로켓그로스 주문 응답의 항목이 객체가 아닙니다. Key=orderItems Index=1 Value=3 (number) "
                          "OrderId=31000000001");
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersFailsWhenRowIsNotObject()
{
    QFETCH(bool, isOrderItem);
    QFETCH(QJsonValue, row);
    QFETCH(QString, expectedError);
    QJsonObject order = rocketGrowthOrder(31000000001, kstDateTime(QDate(2026, 10, 20), QTime(10, 0)),
                                          {rocketGrowthItem(70001, 1, QStringLiteral("1000"))});
    QJsonArray data{order};
    if (isOrderItem) {
        QJsonArray orderItems = order.value(QStringLiteral("orderItems")).toArray();
        orderItems.append(row);
        order.insert(QStringLiteral("orderItems"), orderItems);
        data = QJsonArray{order};
    } else {
        data.append(row);
    }
    const QByteArray body = QJsonDocument(QJsonObject{{QStringLiteral("code"), 200}, {QStringLiteral("data"), data}})
                                .toJson(QJsonDocument::Compact);
    QSet<QString> seenOrderItemKeys;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addRocketGrowthOrders(body, testUntil(), seenOrderItemKeys, days, nextToken,
                                                               dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error), expectedError);
}

void SageCoupangMallSalesSourceTest::addRocketGrowthOrdersFailsWhenResponseCodeIsNotSuccess()
{
    const QByteArray body = QByteArray(R"({"code":"ERROR","message":"fail","data":[]})");
    QSet<QString> seenOrderItemKeys;
    QList<SageSalesDayDto> days = requestedDays(QDate(2026, 10, 20), QDate(2026, 10, 20));
    QString nextToken;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageCoupangMallSalesSource::addRocketGrowthOrders(body, testUntil(), seenOrderItemKeys, days, nextToken,
                                                               dataCheckNotes, error));

    QCOMPARE(error.m_cause, QStringLiteral("쿠팡 응답의 결과 코드가 성공이 아닙니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Key=code Value=ERROR (string)"));
    QCOMPARE(error.m_serverResponse, QString::fromUtf8(body));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
}

void SageCoupangMallSalesSourceTest::rocketGrowthQueryAsksOneMorePaidDay()
{
    QCOMPARE(SageCoupangMallSalesSource::rocketGrowthQuery({QDate(2026, 10, 1), QDate(2026, 10, 31)}, QString()),
             QStringLiteral("paidDateFrom=20261001&paidDateTo=20261101"));
}

void SageCoupangMallSalesSourceTest::rocketGrowthQueryAddsNextToken()
{
    QCOMPARE(SageCoupangMallSalesSource::rocketGrowthQuery({QDate(2026, 10, 20), QDate(2026, 10, 20)},
                                                           QStringLiteral("abc+1")),
             QStringLiteral("paidDateFrom=20261020&paidDateTo=20261021&nextToken=abc%2B1"));
}

void SageCoupangMallSalesSourceTest::paidDateRangesKeepRequestsWithinThirtyDays()
{
    const QList<SageCoupangPaidDateRange> ranges =
        SageCoupangMallSalesSource::paidDateRanges(QDate(2026, 1, 1), QDate(2026, 3, 5));

    QCOMPARE(ranges.size(), 3);
    QCOMPARE(ranges.at(0).m_from, QDate(2026, 1, 1));
    QCOMPARE(ranges.at(0).m_to, QDate(2026, 1, 29));
    QCOMPARE(ranges.at(1).m_from, QDate(2026, 1, 30));
    QCOMPARE(ranges.at(1).m_to, QDate(2026, 2, 27));
    QCOMPARE(ranges.at(2).m_from, QDate(2026, 2, 28));
    QCOMPARE(ranges.at(2).m_to, QDate(2026, 3, 5));
    for (const SageCoupangPaidDateRange& range : ranges) {
        const QDate requestedTo = range.m_to.addDays(1);
        QVERIFY(range.m_from.daysTo(requestedTo) + 1 <= 30);
    }
}

void SageCoupangMallSalesSourceTest::paidDateRangesAreEmptyWhenLastIsBeforeFirst()
{
    QVERIFY(SageCoupangMallSalesSource::paidDateRanges(QDate(2026, 10, 20), QDate(2026, 10, 19)).isEmpty());
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesAddsRocketGrowthOrdersAfterOrderSheets()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = {okResponse(orderSheetsPage(
        {paidOrderSheet(QStringLiteral("1"), QStringLiteral("2026-10-20T10:20:30.000000+09:00"), 12000)}, QString()))};
    responses.append(QList<QByteArray>(5, okResponse(orderSheetsPage({}, QString()))));
    responses.append(
        okResponse(rocketGrowthPage({rocketGrowthOrder(31000000001, kstDateTime(QDate(2026, 10, 20), QTime(10, 40)),
                                                       {rocketGrowthItem(70001, 2, QStringLiteral("27800"))})},
                                    QStringLiteral("rg-2"))));
    responses.append(
        okResponse(rocketGrowthPage({rocketGrowthOrder(31000000001, kstDateTime(QDate(2026, 10, 20), QTime(10, 40)),
                                                       {rocketGrowthItem(70001, 2, QStringLiteral("27800"))}),
                                     rocketGrowthOrder(31000000002, kstDateTime(QDate(2026, 10, 20), QTime(13, 5)),
                                                       {rocketGrowthItem(70003, 1, QStringLiteral("9900"))})},
                                    QJsonValue(QJsonValue::Null))));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    SageMallRequestLimiter rocketGrowthLimiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, rocketGrowthLimiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;
    error.m_kind = SageMallErrorKind::RocketGrowth;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    const QList<QByteArray> lines = requestLines(served);
    QCOMPARE(lines.size(), 8);
    QCOMPARE(lines.at(6), rocketGrowthRequestLine(QByteArray("20261020"), QByteArray("20261021"), QByteArray()));
    QCOMPARE(lines.at(7),
             rocketGrowthRequestLine(QByteArray("20261020"), QByteArray("20261021"), QByteArray("&nextToken=rg-2")));
    for (const QByteArray& request : std::as_const(served.m_requests)) {
        QVERIFY2(request.toLower().contains("\r\nx-market: kr\r\n") == isRocketGrowthRequest(request),
                 request.constData());
    }
    QCOMPARE(error.m_kind, SageMallErrorKind::Connection);
    QCOMPARE(days.size(), 1);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_productOrders, 2.0);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, 67600.0);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_shippingFee, 2500.0);
    QCOMPARE(days.at(0).m_hourBins.at(13).m_paidProductAmount, 9900.0);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 3.0);
    QCOMPARE(daySum(days.at(0)).m_paidProductAmount, 77500.0);
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesAsksRocketGrowthWithinThirtyDayRanges()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(orderSheetsPage({}, QString()))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 8, 1), QDate(2026, 10, 5), pastUntil()), notCanceled(),
                                     days, error),
             qPrintable(causeThenDetail(error)));

    QList<QByteArray> rocketGrowthLines;
    const QList<QByteArray> lines = requestLines(served);
    for (const QByteArray& line : lines) {
        if (line.contains("/rg/orders?")) {
            rocketGrowthLines.append(line);
        }
    }
    QCOMPARE(
        rocketGrowthLines,
        QList<QByteArray>({rocketGrowthRequestLine(QByteArray("20260801"), QByteArray("20260830"), QByteArray()),
                           rocketGrowthRequestLine(QByteArray("20260830"), QByteArray("20260928"), QByteArray()),
                           rocketGrowthRequestLine(QByteArray("20260928"), QByteArray("20261006"), QByteArray())}));
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesCountsOrderItemOnceAcrossPaidDateRanges()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QJsonObject boundaryOrder = rocketGrowthOrder(31000000001, kstDateTime(QDate(2026, 9, 29), QTime(23, 30)),
                                                        {rocketGrowthItem(70001, 2, QStringLiteral("27800"))});
    QList<QByteArray> responses(12, okResponse(orderSheetsPage({}, QString())));
    responses.append(okResponse(rocketGrowthPage({boundaryOrder}, QJsonValue(QJsonValue::Null))));
    responses.append(okResponse(
        rocketGrowthPage({boundaryOrder, rocketGrowthOrder(31000000002, kstDateTime(QDate(2026, 9, 30), QTime(10, 0)),
                                                           {rocketGrowthItem(70003, 1, QStringLiteral("9900"))})},
                         QJsonValue(QJsonValue::Null))));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 9, 1), QDate(2026, 10, 5), pastUntil()), notCanceled(),
                                     days, error),
             qPrintable(causeThenDetail(error)));

    const QList<QByteArray> lines = requestLines(served);
    QCOMPARE(
        lines.mid(12),
        QList<QByteArray>({rocketGrowthRequestLine(QByteArray("20260901"), QByteArray("20260930"), QByteArray()),
                           rocketGrowthRequestLine(QByteArray("20260930"), QByteArray("20261006"), QByteArray())}));
    const qsizetype boundaryDayIndex = QDate(2026, 9, 1).daysTo(QDate(2026, 9, 29));
    QCOMPARE(days.size(), 35);
    QCOMPARE(days.at(boundaryDayIndex).m_hourBins.at(23).m_productOrders, 1.0);
    QCOMPARE(days.at(boundaryDayIndex).m_hourBins.at(23).m_paidProductAmount, 55600.0);
    QCOMPARE(days.at(boundaryDayIndex + 1).m_hourBins.at(10).m_paidProductAmount, 9900.0);
    double productOrders = 0.0;
    for (const SageSalesDayDto& day : std::as_const(days)) {
        productOrders += daySum(day).m_productOrders;
    }
    QCOMPARE(productOrders, 2.0);
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesWaitsOnRocketGrowthLimiterOnlyForRocketGrowth()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, emptyOrderSheetResponses(), served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    SageMallRequestLimiter rocketGrowthLimiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    rocketGrowthLimiter.holdTurnsUntil(SageMall::Coupang, QDeadlineTimer(SAGE_MALL_RETRY_WAIT_MAX_MS * 4));
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, rocketGrowthLimiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(served.m_connectionCount, 6);
    QCOMPARE(error.m_kind, SageMallErrorKind::RocketGrowth);
    QVERIFY(!error.m_cause.isEmpty());
    QVERIFY(days.isEmpty());
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesReportsRocketGrowthHttpFailureAsRocketGrowthError()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = emptyOrderSheetResponses();
    responses.append(
        httpResponse(QByteArray("401 Unauthorized"), QByteArray("{\"code\":401,\"message\":\"Invalid signature\"}")));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(error.m_kind, SageMallErrorKind::RocketGrowth);
    QCOMPARE(causeThenDetail(error), QStringLiteral("키 또는 인증 정보가 올바르지 않습니다."));
    QCOMPARE(error.m_request, QStringLiteral("로켓그로스 paidDateFrom=20261020 paidDateTo=20261021 · 1쪽"));
    QCOMPARE(error.m_serverResponse, QStringLiteral("{\"code\":401,\"message\":\"Invalid signature\"}"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
    QCOMPARE(served.m_connectionCount, 7);
    QVERIFY(days.isEmpty());
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesReportsRocketGrowthFormatErrorAsRocketGrowthError()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = emptyOrderSheetResponses();
    const QByteArray badPage =
        rocketGrowthPage({rocketGrowthOrder(31000000001, kstDateTime(QDate(2026, 10, 20), QTime(10, 40)),
                                            {rocketGrowthItem(70001, 1, QStringLiteral("abc"))})},
                         QString());
    responses.append(okResponse(badPage));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(error.m_kind, SageMallErrorKind::RocketGrowth);
    QCOMPARE(error.m_cause, QStringLiteral("쿠팡 로켓그로스 주문의 금액을 읽을 수 없습니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Key=unitSalesPrice Value=abc (string) OrderId=31000000001"));
    QCOMPARE(error.m_request, QStringLiteral("로켓그로스 paidDateFrom=20261020 paidDateTo=20261021 · 1쪽"));
    QVERIFY(QString::fromUtf8(badPage).size() <= 300);
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
    QCOMPARE(error.m_serverResponse, QString::fromUtf8(badPage));
    QVERIFY(!error.m_serverResponseBytes.has_value());
    QVERIFY(days.isEmpty());
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesEndsRocketGrowthPagesWhenNextTokenRepeats()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = emptyOrderSheetResponses();
    responses.append(okResponse(rocketGrowthPage({}, QJsonValue(5))));
    responses.append(
        okResponse(rocketGrowthPage({rocketGrowthOrder(31000000001, kstDateTime(QDate(2026, 10, 20), QTime(10, 40)),
                                                       {rocketGrowthItem(70001, 2, QStringLiteral("27800"))})},
                                    QJsonValue(5))));
    responses.append(okResponse(rocketGrowthPage({}, QJsonValue(QJsonValue::Null))));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(requestLines(served).size(), 8);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, 55600.0);
    QCOMPARE(
        dataCheckLogLinesWithoutTime(dataCheckLog),
        QStringList({QStringLiteral("COUPANG | 로켓그로스 paidDateFrom=20261020 paidDateTo=20261021 · 2쪽 | 다음 쪽 "
                                    "값을 이번 조회에서 이미 보냄 — 이 조회의 쪽 넘김을 끝내고 받은 것은 그대로 | "
                                    "nextToken=5")}));
}

void SageCoupangMallSalesSourceTest::fetchHourlySalesEndsRocketGrowthPagesWhenNextTokenReturnsToEarlierPage()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveCoupangKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = emptyOrderSheetResponses();
    responses.append(okResponse(rocketGrowthPage({}, QJsonValue(5))));
    responses.append(okResponse(rocketGrowthPage({}, QJsonValue(6))));
    responses.append(okResponse(rocketGrowthPage({}, QJsonValue(5))));
    responses.append(okResponse(rocketGrowthPage({}, QJsonValue(QJsonValue::Null))));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(localHost(server), limiter, limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 20), QDate(2026, 10, 20), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    const QList<QByteArray> lines = requestLines(served);
    QCOMPARE(lines.size(), 9);
    QCOMPARE(lines.at(8),
             rocketGrowthRequestLine(QByteArray("20261020"), QByteArray("20261021"), QByteArray("&nextToken=6")));
    QCOMPARE(
        dataCheckLogLinesWithoutTime(dataCheckLog),
        QStringList({QStringLiteral("COUPANG | 로켓그로스 paidDateFrom=20261020 paidDateTo=20261021 · 3쪽 | 다음 쪽 "
                                    "값을 이번 조회에서 이미 보냄 — 이 조회의 쪽 넘김을 끝내고 받은 것은 그대로 | "
                                    "nextToken=5")}));
}

void SageCoupangMallSalesSourceTest::allRefundsCannotBeDeducted()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageCoupangMallSalesSource source(SAGE_TEST_UNUSED_HOST, limiter, limiter, settings, dataCheckLog);

    QVERIFY(!source.canDeductAllRefunds());
}

QTEST_GUILESS_MAIN(SageCoupangMallSalesSourceTest)
#include "SageCoupangMallSalesSourceTest.moc"
