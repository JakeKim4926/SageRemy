#include "infra/mall/SageNaverMallSalesSource.h"

#include "SageTestMallServer.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesRequest.h"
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
#include <QTimeZone>

#include <functional>

using SageTestMallServer::SageTestServedRequests;
using SageTestMallServer::serveResponses;

namespace {

const QByteArray SAGE_TEST_TOKEN_BODY = QByteArray("{\"access_token\":\"token-1\",\"expires_in\":10800}");
const QString SAGE_TEST_CLIENT_SECRET = QStringLiteral("$2a$04$CCCCCCCCCCCCCCCCCCCCC.");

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

QString localHost(const QTcpServer& server)
{
    return QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort());
}

QJsonObject productOrderContent(const QString& paymentDate, double initialPaymentAmount, double remainPaymentAmount,
                                const QString& packageNumber, const QString& shippingFeeType)
{
    const QJsonObject productOrder{{QStringLiteral("initialPaymentAmount"), initialPaymentAmount},
                                   {QStringLiteral("remainPaymentAmount"), remainPaymentAmount},
                                   {QStringLiteral("packageNumber"), packageNumber},
                                   {QStringLiteral("shippingFeeType"), shippingFeeType},
                                   {QStringLiteral("deliveryFeeAmount"), 3000},
                                   {QStringLiteral("sectionDeliveryFee"), 500},
                                   {QStringLiteral("deliveryDiscountAmount"), 1000}};
    const QJsonObject order{{QStringLiteral("paymentDate"), paymentDate}};
    const QJsonObject content{{QStringLiteral("order"), order}, {QStringLiteral("productOrder"), productOrder}};
    return QJsonObject{{QStringLiteral("content"), content}};
}

QJsonObject paidOrder(const QString& paymentDate, double paymentAmount, const QString& packageNumber)
{
    return productOrderContent(paymentDate, paymentAmount, paymentAmount, packageNumber, QStringLiteral("선결제"));
}

QJsonObject withProductOrderValue(const QJsonObject& orderContent, const QString& key, const QJsonValue& value)
{
    QJsonObject content = orderContent.value(QStringLiteral("content")).toObject();
    QJsonObject productOrder = content.value(QStringLiteral("productOrder")).toObject();
    productOrder.insert(key, value);
    content.insert(QStringLiteral("productOrder"), productOrder);
    return QJsonObject{{QStringLiteral("content"), content}};
}

QByteArray ordersPage(const QList<QJsonObject>& contents, bool hasNext)
{
    QJsonArray contentArray;
    for (const QJsonObject& content : contents) {
        contentArray.append(content);
    }
    const QJsonObject pagination{
        {QStringLiteral("page"), 1}, {QStringLiteral("size"), 300}, {QStringLiteral("hasNext"), hasNext}};
    const QJsonObject data{{QStringLiteral("contents"), contentArray}, {QStringLiteral("pagination"), pagination}};
    return QJsonDocument(QJsonObject{{QStringLiteral("data"), data}}).toJson(QJsonDocument::Compact);
}

QList<SageSalesBinDto> emptyHourBins()
{
    return QList<SageSalesBinDto>(24);
}

QDateTime kstDateTime(const QDate& date, const QTime& time)
{
    return QDateTime(date, time, kstTimeZone());
}

QDateTime testDayStart()
{
    return kstDateTime(QDate(2026, 10, 20), QTime(0, 0));
}

QDateTime testDayEnd()
{
    return kstDateTime(QDate(2026, 10, 20), QTime(23, 59, 59, 999));
}

QDateTime testNow()
{
    return kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 10));
}

bool saveNaverKeys(const SageMallSettingsRepository& settings)
{
    QString error;
    return settings.saveCredentials(
        SageMall::Naver,
        {{SAGE_MALL_KEY_CLIENT_ID, QStringLiteral("client-1")}, {SAGE_MALL_KEY_CLIENT_SECRET, SAGE_TEST_CLIENT_SECRET}},
        error);
}

std::function<bool()> notCanceled()
{
    return []() { return false; };
}

SageHourlySalesRequest hourlyRequest(const QDate& firstDate, const QDate& lastDate)
{
    SageHourlySalesRequest request;
    request.m_mall = SageMall::Naver;
    request.m_firstDate = firstDate;
    request.m_lastDate = lastDate;
    return request;
}

}

class SageNaverMallSalesSourceTest : public QObject
{
    Q_OBJECT

private slots:
    void addProductOrdersCountsPackageShippingFeeOnce();
    void addProductOrdersSkipsShippingFeeOfPackageSeenOnEarlierPage();
    void addProductOrdersCountsShippingFeeOfEachOrderWithoutPackageNumber();
    void addProductOrdersSkipsCollectOnDeliveryShippingFee();
    void addProductOrdersDeductsPartialRefundWithoutCountingOrder();
    void addProductOrdersCountsFullyRefundedOrder();
    void addProductOrdersPutsOrderInKstPaymentHour();
    void addProductOrdersFailsWhenPaymentDateCannotBeRead();
    void addProductOrdersFailsWhenPaymentDateHasNoOffset();
    void addProductOrdersFailsWhenPaymentDateIsOutsideWindow_data();
    void addProductOrdersFailsWhenPaymentDateIsOutsideWindow();
    void addProductOrdersAcceptsPaymentDateOnWindowEdges();
    void addProductOrdersFailsWhenBodyIsNotJson();
    void addProductOrdersFailsWhenDataIsMissing_data();
    void addProductOrdersFailsWhenDataIsMissing();
    void addProductOrdersFailsWhenAmountIsNotNumber_data();
    void addProductOrdersFailsWhenAmountIsNotNumber();
    void addProductOrdersReadsNoShippingFeeFieldsOfCollectOnDeliveryOrder();
    void ordersQueryAsksPaymentWindowPage();
    void dayWindowEndIsFiveSecondsBeforeNowForToday();
    void dayWindowEndIsDayEndForPastDay();
    void dayWindowEndIsBeforeDayStartRightAfterMidnight();
    void todayHourBinsKeepHoursUpToCurrentHour();
    void todayHourBinsKeepWholeHoursBeforeEndHour();
    void comparisonWindowEndIsCurrentWindowEndOneDayEarlier();
    void comparisonWindowEndKeepsWindowEndForWholeHours();
    void fetchHourlySalesRequestsPagesUntilHasNextIsFalse();
    void fetchHourlySalesReportsHttpFailure();
    void fetchHourlySalesEndsWhenCanceled();
    void fetchHourlySalesFailsWithoutKeys();
    void fetchMallSalesTodayCountsPreviousDayUpToCurrentWindowEnd();
    void fetchMallSalesSumsDaysForDayRange();
};

void SageNaverMallSalesSourceTest::addProductOrdersCountsPackageShippingFeeOnce()
{
    const QByteArray body =
        ordersPage({paidOrder(QStringLiteral("2026-10-20T10:05:00.000+09:00"), 10000.0, QStringLiteral("P1")),
                    paidOrder(QStringLiteral("2026-10-20T10:05:00.000+09:00"), 5000.0, QStringLiteral("P1"))},
                   true);
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(body, testDayStart(), testDayEnd(), seenPackageNumbers,
                                                        hourBins, hasNext, error),
             qPrintable(error));

    QVERIFY(hasNext);
    QCOMPARE(hourBins.at(10).m_productOrders, 2.0);
    QCOMPARE(hourBins.at(10).m_paidProductAmount, 15000.0);
    QCOMPARE(hourBins.at(10).m_refundedProductAmount, 0.0);
    QCOMPARE(hourBins.at(10).m_refundedProductOrders, 0.0);
    QCOMPARE(hourBins.at(10).m_shippingFee, 2500.0);
    QCOMPARE(hourBins.at(10).m_visitors, 0.0);
}

void SageNaverMallSalesSourceTest::addProductOrdersSkipsShippingFeeOfPackageSeenOnEarlierPage()
{
    QSet<QString> seenPackageNumbers{QStringLiteral("P1")};
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = true;
    QString error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({paidOrder(QStringLiteral("2026-10-20T11:00:00.000+09:00"), 7000.0, QStringLiteral("P1")),
                             paidOrder(QStringLiteral("2026-10-20T11:00:00.000+09:00"), 8000.0, QStringLiteral("P2"))},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, error),
             qPrintable(error));

    QVERIFY(!hasNext);
    QCOMPARE(hourBins.at(11).m_productOrders, 2.0);
    QCOMPARE(hourBins.at(11).m_shippingFee, 2500.0);
    QVERIFY(seenPackageNumbers.contains(QStringLiteral("P2")));
}

void SageNaverMallSalesSourceTest::addProductOrdersCountsShippingFeeOfEachOrderWithoutPackageNumber()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({paidOrder(QStringLiteral("2026-10-20T15:00:00.000+09:00"), 6000.0, QString()),
                             paidOrder(QStringLiteral("2026-10-20T15:00:00.000+09:00"), 4000.0, QString())},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, error),
             qPrintable(error));

    QCOMPARE(hourBins.at(15).m_productOrders, 2.0);
    QCOMPARE(hourBins.at(15).m_paidProductAmount, 10000.0);
    QCOMPARE(hourBins.at(15).m_shippingFee, 5000.0);
    QVERIFY(seenPackageNumbers.isEmpty());
}

void SageNaverMallSalesSourceTest::addProductOrdersSkipsCollectOnDeliveryShippingFee()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({productOrderContent(QStringLiteral("2026-10-20T12:00:00.000+09:00"), 9000.0, 9000.0,
                                                 QStringLiteral("P1"), QStringLiteral("착불"))},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, error),
             qPrintable(error));

    QCOMPARE(hourBins.at(12).m_productOrders, 1.0);
    QCOMPARE(hourBins.at(12).m_paidProductAmount, 9000.0);
    QCOMPARE(hourBins.at(12).m_shippingFee, 0.0);
}

void SageNaverMallSalesSourceTest::addProductOrdersDeductsPartialRefundWithoutCountingOrder()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({productOrderContent(QStringLiteral("2026-10-20T13:00:00.000+09:00"), 10000.0, 4000.0,
                                                 QStringLiteral("P1"), QStringLiteral("선결제"))},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, error),
             qPrintable(error));

    QCOMPARE(hourBins.at(13).m_productOrders, 1.0);
    QCOMPARE(hourBins.at(13).m_paidProductAmount, 10000.0);
    QCOMPARE(hourBins.at(13).m_refundedProductAmount, 6000.0);
    QCOMPARE(hourBins.at(13).m_refundedProductOrders, 0.0);
}

void SageNaverMallSalesSourceTest::addProductOrdersCountsFullyRefundedOrder()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({productOrderContent(QStringLiteral("2026-10-20T14:00:00.000+09:00"), 10000.0, 0.0,
                                                 QStringLiteral("P1"), QStringLiteral("선결제")),
                             productOrderContent(QStringLiteral("2026-10-20T14:10:00.000+09:00"), 0.0, 0.0,
                                                 QStringLiteral("P2"), QStringLiteral("선결제"))},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, error),
             qPrintable(error));

    QCOMPARE(hourBins.at(14).m_productOrders, 2.0);
    QCOMPARE(hourBins.at(14).m_refundedProductAmount, 10000.0);
    QCOMPARE(hourBins.at(14).m_refundedProductOrders, 1.0);
}

void SageNaverMallSalesSourceTest::addProductOrdersPutsOrderInKstPaymentHour()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({paidOrder(QStringLiteral("2026-10-20T00:00:00.000+09:00"), 1000.0, QStringLiteral("P1")),
                             paidOrder(QStringLiteral("2026-10-20T01:30:00.000Z"), 2000.0, QStringLiteral("P2")),
                             paidOrder(QStringLiteral("2026-10-20T23:59:59.999+09:00"), 3000.0, QStringLiteral("P3"))},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, error),
             qPrintable(error));

    QCOMPARE(hourBins.at(0).m_paidProductAmount, 1000.0);
    QCOMPARE(hourBins.at(10).m_paidProductAmount, 2000.0);
    QCOMPARE(hourBins.at(23).m_paidProductAmount, 3000.0);
    QCOMPARE(hourBins.at(1).m_productOrders, 0.0);
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenPaymentDateCannotBeRead()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(
        ordersPage({paidOrder(QStringLiteral("2026-10-20T10:00:00.000+09:00"), 1000.0, QStringLiteral("P1")),
                    paidOrder(QStringLiteral("not-a-date"), 2000.0, QStringLiteral("P2"))},
                   false),
        testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, error));

    QCOMPARE(error, QStringLiteral("네이버 상품주문의 결제 시각을 읽을 수 없습니다. Value=not-a-date"));
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenPaymentDateHasNoOffset()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(
        ordersPage({paidOrder(QStringLiteral("2026-10-20T10:00:00.000"), 1000.0, QStringLiteral("P1"))}, false),
        testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, error));

    QCOMPARE(error, QStringLiteral("네이버 상품주문의 결제 시각을 읽을 수 없습니다. Value=2026-10-20T10:00:00.000"));
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenPaymentDateIsOutsideWindow_data()
{
    QTest::addColumn<QString>("paymentDate");
    QTest::newRow("before window") << QStringLiteral("2026-10-19T23:59:59.999+09:00");
    QTest::newRow("after window") << QStringLiteral("2026-10-20T14:32:05.001+09:00");
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenPaymentDateIsOutsideWindow()
{
    QFETCH(QString, paymentDate);
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(
        ordersPage({paidOrder(paymentDate, 1000.0, QStringLiteral("P1"))}, false), testDayStart(),
        kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5)), seenPackageNumbers, hourBins, hasNext, error));

    QCOMPARE(error, QStringLiteral("네이버 상품주문의 결제 시각을 읽을 수 없습니다. Value=%1").arg(paymentDate));
}

void SageNaverMallSalesSourceTest::addProductOrdersAcceptsPaymentDateOnWindowEdges()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({paidOrder(QStringLiteral("2026-10-20T00:00:00.000+09:00"), 1000.0, QStringLiteral("P1")),
                             paidOrder(QStringLiteral("2026-10-20T14:32:05.000+09:00"), 2000.0, QStringLiteral("P2"))},
                            false),
                 testDayStart(), kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5)), seenPackageNumbers, hourBins,
                 hasNext, error),
             qPrintable(error));

    QCOMPARE(hourBins.at(0).m_paidProductAmount, 1000.0);
    QCOMPARE(hourBins.at(14).m_paidProductAmount, 2000.0);
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenBodyIsNotJson()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(QByteArray("<html>busy</html>"), testDayStart(), testDayEnd(),
                                                        seenPackageNumbers, hourBins, hasNext, error));

    QCOMPARE(error, QStringLiteral("네이버 주문 응답을 읽을 수 없습니다. Body=<html>busy</html>"));
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenDataIsMissing_data()
{
    QTest::addColumn<QByteArray>("body");
    QTest::newRow("data") << QByteArray("{\"code\":\"OK\"}");
    QTest::newRow("contents") << QByteArray("{\"data\":{\"pagination\":{\"hasNext\":false}}}");
    QTest::newRow("pagination") << QByteArray("{\"data\":{\"contents\":[]}}");
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenDataIsMissing()
{
    QFETCH(QByteArray, body);
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(body, testDayStart(), testDayEnd(), seenPackageNumbers,
                                                        hourBins, hasNext, error));

    QCOMPARE(error, QStringLiteral("네이버 주문 응답을 읽을 수 없습니다. Body=%1").arg(QString::fromUtf8(body)));
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenAmountIsNotNumber_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<QJsonValue>("value");
    QTest::addColumn<QString>("shownValue");
    QTest::newRow("initial text") << QStringLiteral("initialPaymentAmount") << QJsonValue(QStringLiteral("10000"))
                                  << QStringLiteral("10000");
    QTest::newRow("remain missing") << QStringLiteral("remainPaymentAmount") << QJsonValue(QJsonValue::Undefined)
                                    << QString();
    QTest::newRow("delivery null") << QStringLiteral("deliveryFeeAmount") << QJsonValue(QJsonValue::Null) << QString();
    QTest::newRow("section missing") << QStringLiteral("sectionDeliveryFee") << QJsonValue(QJsonValue::Undefined)
                                     << QString();
    QTest::newRow("discount text") << QStringLiteral("deliveryDiscountAmount") << QJsonValue(QStringLiteral("1000"))
                                   << QStringLiteral("1000");
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenAmountIsNotNumber()
{
    QFETCH(QString, key);
    QFETCH(QJsonValue, value);
    QFETCH(QString, shownValue);
    const QJsonObject order = paidOrder(QStringLiteral("2026-10-20T10:00:00.000+09:00"), 1000.0, QStringLiteral("P1"));
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(ordersPage({withProductOrderValue(order, key, value)}, false),
                                                        testDayStart(), testDayEnd(), seenPackageNumbers, hourBins,
                                                        hasNext, error));

    QCOMPARE(error, QStringLiteral("네이버 상품주문의 금액을 읽을 수 없습니다. Key=%1 Value=%2").arg(key, shownValue));
}

void SageNaverMallSalesSourceTest::addProductOrdersReadsNoShippingFeeFieldsOfCollectOnDeliveryOrder()
{
    QJsonObject collectOrder = productOrderContent(QStringLiteral("2026-10-20T12:00:00.000+09:00"), 9000.0, 9000.0,
                                                   QStringLiteral("P1"), QStringLiteral("착불"));
    collectOrder = withProductOrderValue(collectOrder, QStringLiteral("deliveryFeeAmount"), QJsonValue::Undefined);
    collectOrder = withProductOrderValue(collectOrder, QStringLiteral("sectionDeliveryFee"), QJsonValue::Undefined);
    collectOrder = withProductOrderValue(collectOrder, QStringLiteral("deliveryDiscountAmount"), QJsonValue::Undefined);
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QString error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(ordersPage({collectOrder}, false), testDayStart(), testDayEnd(),
                                                        seenPackageNumbers, hourBins, hasNext, error),
             qPrintable(error));

    QCOMPARE(hourBins.at(12).m_paidProductAmount, 9000.0);
    QCOMPARE(hourBins.at(12).m_shippingFee, 0.0);
}

void SageNaverMallSalesSourceTest::ordersQueryAsksPaymentWindowPage()
{
    QCOMPARE(SageNaverMallSalesSource::ordersQuery(kstDateTime(QDate(2026, 10, 20), QTime(0, 0)),
                                                   kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5)), 2),
             QStringLiteral("from=2026-10-20T00%3A00%3A00.000%2B09%3A00&to=2026-10-20T14%3A32%3A05.000%2B09%3A00"
                            "&rangeType=PAYED_DATETIME&pageSize=300&page=2"));
}

void SageNaverMallSalesSourceTest::dayWindowEndIsFiveSecondsBeforeNowForToday()
{
    QCOMPARE(SageNaverMallSalesSource::dayWindowEnd(QDate(2026, 10, 20), testNow()),
             kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5)));
    QCOMPARE(SageNaverMallSalesSource::dayWindowEnd(QDate(2026, 10, 20),
                                                    QDateTime(QDate(2026, 10, 20), QTime(5, 32, 10), QTimeZone::UTC)),
             kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5)));
}

void SageNaverMallSalesSourceTest::dayWindowEndIsDayEndForPastDay()
{
    QCOMPARE(SageNaverMallSalesSource::dayWindowEnd(QDate(2026, 10, 19), testNow()),
             kstDateTime(QDate(2026, 10, 19), QTime(23, 59, 59, 999)));
}

void SageNaverMallSalesSourceTest::dayWindowEndIsBeforeDayStartRightAfterMidnight()
{
    const QDateTime windowEnd =
        SageNaverMallSalesSource::dayWindowEnd(QDate(2026, 10, 20), kstDateTime(QDate(2026, 10, 20), QTime(0, 0, 3)));

    QVERIFY(windowEnd < QDate(2026, 10, 20).startOfDay(kstTimeZone()));
}

void SageNaverMallSalesSourceTest::todayHourBinsKeepHoursUpToCurrentHour()
{
    QList<SageSalesBinDto> dayHourBins = emptyHourBins();
    for (int hour = 0; hour < 24; ++hour) {
        dayHourBins[hour].m_productOrders = hour;
    }

    const QList<SageSalesBinDto> bins = SageNaverMallSalesSource::todayHourBins(
        dayHourBins, SageSalesPeriodRange::fromToday(QDate(2026, 10, 20), QTime(0, 0), QTime(14, 32)));

    QCOMPARE(bins.size(), 15);
    QCOMPARE(bins.first().m_productOrders, 0.0);
    QCOMPARE(bins.last().m_productOrders, 14.0);
}

void SageNaverMallSalesSourceTest::todayHourBinsKeepWholeHoursBeforeEndHour()
{
    QList<SageSalesBinDto> dayHourBins = emptyHourBins();
    for (int hour = 0; hour < 24; ++hour) {
        dayHourBins[hour].m_productOrders = hour;
    }

    const QList<SageSalesBinDto> bins = SageNaverMallSalesSource::todayHourBins(
        dayHourBins, SageSalesPeriodRange::fromTodayHours(QDate(2026, 10, 20), QTime(9, 0), QTime(13, 0)));

    QCOMPARE(bins.size(), 4);
    QCOMPARE(bins.first().m_productOrders, 9.0);
    QCOMPARE(bins.last().m_productOrders, 12.0);
}

void SageNaverMallSalesSourceTest::comparisonWindowEndIsCurrentWindowEndOneDayEarlier()
{
    const QDateTime now = kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 45));
    const QDateTime previousDayEnd = SageNaverMallSalesSource::dayWindowEnd(QDate(2026, 10, 19), now);
    const QDateTime currentDayEnd = SageNaverMallSalesSource::dayWindowEnd(QDate(2026, 10, 20), now);

    const QDateTime windowEnd = SageNaverMallSalesSource::comparisonWindowEnd(
        SageSalesPeriodRange::fromToday(QDate(2026, 10, 20), QTime(0, 0), QTime(14, 32)), previousDayEnd,
        currentDayEnd);

    QCOMPARE(currentDayEnd, kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 40)));
    QCOMPARE(windowEnd, kstDateTime(QDate(2026, 10, 19), QTime(14, 32, 40)));
}

void SageNaverMallSalesSourceTest::comparisonWindowEndKeepsWindowEndForWholeHours()
{
    const QDateTime previousDayEnd = kstDateTime(QDate(2026, 10, 19), QTime(23, 59, 59, 999));

    QCOMPARE(SageNaverMallSalesSource::comparisonWindowEnd(
                 SageSalesPeriodRange::fromTodayHours(QDate(2026, 10, 20), QTime(9, 0), QTime(13, 0)), previousDayEnd,
                 kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5))),
             previousDayEnd);
}

void SageNaverMallSalesSourceTest::fetchHourlySalesRequestsPagesUntilHasNextIsFalse()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(
        server,
        {okResponse(SAGE_TEST_TOKEN_BODY),
         okResponse(ordersPage(
             {paidOrder(QStringLiteral("2026-10-18T10:15:00.000+09:00"), 10000.0, QStringLiteral("P1"))}, true)),
         okResponse(ordersPage({}, true)),
         okResponse(ordersPage(
             {paidOrder(QStringLiteral("2026-10-18T11:20:00.000+09:00"), 20000.0, QStringLiteral("P2"))}, false)),
         okResponse(ordersPage({}, false))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>()};
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, testNow);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY2(
        source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 19)), notCanceled(), days, error),
        qPrintable(error));

    QCOMPARE(served.m_connectionCount, 5);
    QVERIFY(served.m_requests.at(0).startsWith("POST /v1/oauth2/token"));
    QVERIFY(served.m_requests.at(1).contains("Authorization: Bearer token-1"));
    QVERIFY(served.m_requests.at(1).contains("from=2026-10-18T00"));
    QVERIFY(served.m_requests.at(1).contains("page=1 "));
    QVERIFY(served.m_requests.at(2).contains("page=2 "));
    QVERIFY(served.m_requests.at(3).contains("page=3 "));
    QVERIFY(served.m_requests.at(4).contains("from=2026-10-19T00"));
    QVERIFY(served.m_requests.at(4).contains("page=1 "));
    QCOMPARE(days.size(), 2);
    QCOMPARE(days.at(0).m_date, QDate(2026, 10, 18));
    QCOMPARE(days.at(0).m_hourBins.size(), 24);
    QVERIFY(!days.at(0).m_isVisitorsProvided);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, 10000.0);
    QCOMPARE(days.at(0).m_hourBins.at(11).m_paidProductAmount, 20000.0);
    QCOMPARE(days.at(1).m_date, QDate(2026, 10, 19));
    QCOMPARE(days.at(1).m_hourBins.size(), 24);
    QVERIFY(!days.at(1).m_isVisitorsProvided);
    QCOMPARE(days.at(1).m_hourBins.at(10).m_productOrders, 0.0);
}

void SageNaverMallSalesSourceTest::fetchHourlySalesReportsHttpFailure()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(
        server,
        {okResponse(SAGE_TEST_TOKEN_BODY), httpResponse(QByteArray("500 Internal Server Error"), QByteArray("oops"))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>()};
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, testNow);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY(
        !source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 19)), notCanceled(), days, error));

    QVERIFY2(error.startsWith(QStringLiteral("연결 실패 (HTTP 500)")), qPrintable(error));
    QCOMPARE(served.m_connectionCount, 2);
}

void SageNaverMallSalesSourceTest::fetchHourlySalesEndsWhenCanceled()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY), okResponse(ordersPage({}, true))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>()};
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, testNow);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY(!source.fetchHourlySales(
        hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 19)), [&served]() { return served.m_connectionCount >= 2; },
        days, error));

    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=naver"));
    QCOMPARE(served.m_connectionCount, 2);
}

void SageNaverMallSalesSourceTest::fetchHourlySalesFailsWithoutKeys()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY)}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>()};
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, testNow);
    QList<SageSalesDayDto> days;
    QString error;

    QVERIFY(
        !source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18)), notCanceled(), days, error));

    QCOMPARE(error, QStringLiteral("연동 정보가 없는 쇼핑몰입니다. Mall=naver"));
    QCOMPARE(served.m_connectionCount, 0);
}

void SageNaverMallSalesSourceTest::fetchMallSalesTodayCountsPreviousDayUpToCurrentWindowEnd()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(
        server,
        {okResponse(SAGE_TEST_TOKEN_BODY),
         okResponse(
             ordersPage({paidOrder(QStringLiteral("2026-10-19T13:10:00.000+09:00"), 1000.0, QStringLiteral("P1")),
                         paidOrder(QStringLiteral("2026-10-19T14:32:05.000+09:00"), 2000.0, QStringLiteral("P2"))},
                        false)),
         okResponse(ordersPage(
             {paidOrder(QStringLiteral("2026-10-20T09:05:00.000+09:00"), 8000.0, QStringLiteral("P4"))}, false))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>()};
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, testNow);
    SageSalesRequest request;
    request.m_mall = SageMall::Naver;
    request.m_range = SageSalesPeriodRange::fromToday(QDate(2026, 10, 20), QTime(0, 0), QTime(14, 32));
    SageMallSalesDto sales;
    QString error;

    QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error));

    QCOMPARE(served.m_connectionCount, 3);
    QVERIFY(served.m_requests.at(1).contains("from=2026-10-19T00"));
    QVERIFY(served.m_requests.at(1).contains("to=2026-10-19T14%3A32%3A05.000%2B09%3A00"));
    QVERIFY(served.m_requests.at(2).contains("from=2026-10-20T00"));
    QVERIFY(served.m_requests.at(2).contains("to=2026-10-20T14%3A32%3A05.000%2B09%3A00"));
    QCOMPARE(sales.m_mall, SageMall::Naver);
    QVERIFY(!sales.m_isVisitorsProvided);
    QCOMPARE(sales.m_currentBins.size(), 15);
    QCOMPARE(sales.m_previousBins.size(), 15);
    QCOMPARE(sales.m_currentBins.at(9).m_paidProductAmount, 8000.0);
    QCOMPARE(sales.m_previousBins.at(13).m_paidProductAmount, 1000.0);
    QCOMPARE(sales.m_previousBins.at(14).m_paidProductAmount, 2000.0);
    QCOMPARE(sales.m_previousBins.at(14).m_productOrders, 1.0);
}

void SageNaverMallSalesSourceTest::fetchMallSalesSumsDaysForDayRange()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(
        server,
        {okResponse(SAGE_TEST_TOKEN_BODY),
         okResponse(ordersPage(
             {paidOrder(QStringLiteral("2026-10-18T08:00:00.000+09:00"), 10000.0, QStringLiteral("P1"))}, false)),
         okResponse(
             ordersPage({paidOrder(QStringLiteral("2026-10-19T09:00:00.000+09:00"), 10000.0, QStringLiteral("P2")),
                         paidOrder(QStringLiteral("2026-10-19T21:00:00.000+09:00"), 20000.0, QStringLiteral("P3"))},
                        false))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>()};
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, testNow);
    SageSalesRequest request;
    request.m_mall = SageMall::Naver;
    request.m_range = SageSalesPeriodRange::fromCustomDays(QDate(2026, 10, 19), QDate(2026, 10, 19));
    SageMallSalesDto sales;
    QString error;

    QVERIFY2(source.fetchMallSales(request, notCanceled(), sales, error), qPrintable(error));

    QCOMPARE(served.m_connectionCount, 3);
    QVERIFY(!sales.m_isVisitorsProvided);
    QCOMPARE(sales.m_currentBins.size(), 1);
    QCOMPARE(sales.m_currentBins.at(0).m_paidProductAmount, 30000.0);
    QCOMPARE(sales.m_currentBins.at(0).m_productOrders, 2.0);
    QCOMPARE(sales.m_currentBins.at(0).m_shippingFee, 5000.0);
    QCOMPARE(sales.m_previousBins.size(), 1);
    QCOMPARE(sales.m_previousBins.at(0).m_paidProductAmount, 10000.0);
    QCOMPARE(sales.m_previousBins.at(0).m_shippingFee, 2500.0);
}

QTEST_GUILESS_MAIN(SageNaverMallSalesSourceTest)
#include "SageNaverMallSalesSourceTest.moc"
