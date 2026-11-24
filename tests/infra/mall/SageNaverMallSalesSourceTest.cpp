#include "infra/mall/SageNaverMallSalesSource.h"

#include "SageDefine.h"
#include "SageTestMallSales.h"
#include "SageTestMallServer.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageMallDataCheckLog.h"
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
using SageTestMallSales::testUntil;
using SageTestMallServer::httpResponse;
using SageTestMallServer::localHost;
using SageTestMallServer::okResponse;
using SageTestMallServer::SAGE_TEST_UNUSED_HOST;
using SageTestMallServer::SageTestServedRequests;
using SageTestMallServer::serveResponses;

namespace {

const QByteArray SAGE_TEST_TOKEN_BODY = QByteArray("{\"access_token\":\"token-1\",\"expires_in\":10800}");
const QByteArray SAGE_TEST_SECOND_TOKEN_BODY = QByteArray("{\"access_token\":\"token-2\",\"expires_in\":10800}");
const QString SAGE_TEST_CLIENT_SECRET = QStringLiteral("$2a$04$CCCCCCCCCCCCCCCCCCCCC.");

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

QDateTime testDayStart()
{
    return kstDateTime(QDate(2026, 10, 20), QTime(0, 0));
}

QDateTime testDayEnd()
{
    return kstDateTime(QDate(2026, 10, 20), QTime(23, 59, 59, 999));
}

bool saveNaverKeys(const SageMallSettingsRepository& settings, const QString& clientId = QStringLiteral("client-1"))
{
    SageMallFetchErrorDto error;
    return settings.saveCredentials(
        SageMall::Naver, {{SAGE_MALL_KEY_CLIENT_ID, clientId}, {SAGE_MALL_KEY_CLIENT_SECRET, SAGE_TEST_CLIENT_SECRET}},
        error);
}

int tokenRequestCount(const SageTestServedRequests& served)
{
    int count = 0;
    for (const QByteArray& request : served.m_requests) {
        if (request.startsWith("POST /v1/oauth2/token")) {
            ++count;
        }
    }
    return count;
}

SageHourlySalesRequest hourlyRequest(const QDate& firstDate, const QDate& lastDate, const QDateTime& until)
{
    SageHourlySalesRequest request;
    request.m_mall = SageMall::Naver;
    request.m_firstDate = firstDate;
    request.m_lastDate = lastDate;
    request.m_until = until;
    return request;
}

bool fetchPastDay(const SageNaverMallSalesSource& source, SageMallFetchErrorDto& outError)
{
    QList<SageSalesDayDto> days;
    return source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 19), QDate(2026, 10, 19), testUntil()), notCanceled(),
                                   days, outError);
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
    void addProductOrdersSkipsPaymentDateOutsideWindow_data();
    void addProductOrdersSkipsPaymentDateOutsideWindow();
    void addProductOrdersAcceptsPaymentDateOnWindowEdges();
    void addProductOrdersFailsWhenBodyIsNotJson();
    void addProductOrdersFailsWhenDataIsMissing_data();
    void addProductOrdersFailsWhenDataIsMissing();
    void addProductOrdersFailsWhenAmountIsNotNumber_data();
    void addProductOrdersFailsWhenAmountIsNotNumber();
    void addProductOrdersReadsNoShippingFeeFieldsOfCollectOnDeliveryOrder();
    void ordersQueryAsksPaymentWindowPage();
    void dayWindowEndIsUntilForToday();
    void dayWindowEndIsDayEndForPastDay();
    void dayWindowEndIsBeforeDayStartRightAfterMidnight();
    void emptySalesDaysHasZeroHourBinsForEveryDay();
    void emptySalesDaysIsEmptyWhenLastDateIsBeforeFirstDate();
    void salesDayIndexIsDaysFromFirstDay();
    void salesDayIndexIsNoneOutsideDays();
    void fetchHourlySalesRequestsPagesUntilHasNextIsFalse();
    void fetchHourlySalesAsksUntilAsLastDayWindowEnd();
    void fetchHourlySalesReportsHttpFailure();
    void fetchHourlySalesReportsEmptyHttpFailureBodyAsMissing();
    void fetchHourlySalesMarksBadValueInLongPageAsTooLongWithReceivedBodySize();
    void fetchHourlySalesSkipsPaymentDateOutsideWindowAndWritesDataCheckLog();
    void fetchHourlySalesEndsWhenCanceled();
    void fetchHourlySalesFailsWithoutKeys();
    void fetchHourlySalesFailsWithoutUntil();
    void accessTokenReuseMsIsExpiresInMinusMargin_data();
    void accessTokenReuseMsIsExpiresInMinusMargin();
    void accessTokenReuseMsIsEmptyWhenExpiresInCannotBeReused_data();
    void accessTokenReuseMsIsEmptyWhenExpiresInCannotBeReused();
    void fetchHourlySalesReusesAccessTokenOnNextCall_data();
    void fetchHourlySalesReusesAccessTokenOnNextCall();
    void fetchHourlySalesRequestsAccessTokenEachCallWithoutExpiresIn();
    void fetchHourlySalesRequestsAccessTokenAgainAfterReuseExpires();
    void fetchHourlySalesRequestsAccessTokenAgainWhenKeysChange();
    void fetchHourlySalesRenewsRememberedAccessTokenOnceWhenUnauthorized();
    void fetchHourlySalesFailsWhenRenewedAccessTokenIsAlsoUnauthorized();
    void visitorsCannotBeProvided();
    void allRefundsCanBeDeducted();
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
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(body, testDayStart(), testDayEnd(), seenPackageNumbers,
                                                        hourBins, hasNext, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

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
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({paidOrder(QStringLiteral("2026-10-20T11:00:00.000+09:00"), 7000.0, QStringLiteral("P1")),
                             paidOrder(QStringLiteral("2026-10-20T11:00:00.000+09:00"), 8000.0, QStringLiteral("P2"))},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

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
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({paidOrder(QStringLiteral("2026-10-20T15:00:00.000+09:00"), 6000.0, QString()),
                             paidOrder(QStringLiteral("2026-10-20T15:00:00.000+09:00"), 4000.0, QString())},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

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
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({productOrderContent(QStringLiteral("2026-10-20T12:00:00.000+09:00"), 9000.0, 9000.0,
                                                 QStringLiteral("P1"), QStringLiteral("착불"))},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(hourBins.at(12).m_productOrders, 1.0);
    QCOMPARE(hourBins.at(12).m_paidProductAmount, 9000.0);
    QCOMPARE(hourBins.at(12).m_shippingFee, 0.0);
}

void SageNaverMallSalesSourceTest::addProductOrdersDeductsPartialRefundWithoutCountingOrder()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({productOrderContent(QStringLiteral("2026-10-20T13:00:00.000+09:00"), 10000.0, 4000.0,
                                                 QStringLiteral("P1"), QStringLiteral("선결제"))},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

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
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({productOrderContent(QStringLiteral("2026-10-20T14:00:00.000+09:00"), 10000.0, 0.0,
                                                 QStringLiteral("P1"), QStringLiteral("선결제")),
                             productOrderContent(QStringLiteral("2026-10-20T14:10:00.000+09:00"), 0.0, 0.0,
                                                 QStringLiteral("P2"), QStringLiteral("선결제"))},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(hourBins.at(14).m_productOrders, 2.0);
    QCOMPARE(hourBins.at(14).m_refundedProductAmount, 10000.0);
    QCOMPARE(hourBins.at(14).m_refundedProductOrders, 1.0);
}

void SageNaverMallSalesSourceTest::addProductOrdersPutsOrderInKstPaymentHour()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({paidOrder(QStringLiteral("2026-10-20T00:00:00.000+09:00"), 1000.0, QStringLiteral("P1")),
                             paidOrder(QStringLiteral("2026-10-20T01:30:00.000Z"), 2000.0, QStringLiteral("P2")),
                             paidOrder(QStringLiteral("2026-10-20T23:59:59.999+09:00"), 3000.0, QStringLiteral("P3"))},
                            false),
                 testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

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
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(
        ordersPage({paidOrder(QStringLiteral("2026-10-20T10:00:00.000+09:00"), 1000.0, QStringLiteral("P1")),
                    paidOrder(QStringLiteral("not-a-date"), 2000.0, QStringLiteral("P2"))},
                   false),
        testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, dataCheckNotes, error));

    QCOMPARE(error.m_cause, QStringLiteral("네이버 상품주문의 결제 시각을 읽을 수 없습니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Value=not-a-date"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::TooLong);
    QVERIFY(error.m_serverResponse.isEmpty());
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenPaymentDateHasNoOffset()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(
        ordersPage({paidOrder(QStringLiteral("2026-10-20T10:00:00.000"), 1000.0, QStringLiteral("P1"))}, false),
        testDayStart(), testDayEnd(), seenPackageNumbers, hourBins, hasNext, dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("네이버 상품주문의 결제 시각을 읽을 수 없습니다. Value=2026-10-20T10:00:00.000"));
}

void SageNaverMallSalesSourceTest::addProductOrdersSkipsPaymentDateOutsideWindow_data()
{
    QTest::addColumn<QString>("paymentDate");
    QTest::newRow("before window") << QStringLiteral("2026-10-19T23:59:59.999+09:00");
    QTest::newRow("after window") << QStringLiteral("2026-10-20T14:32:05.001+09:00");
}

void SageNaverMallSalesSourceTest::addProductOrdersSkipsPaymentDateOutsideWindow()
{
    QFETCH(QString, paymentDate);
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({withProductOrderValue(paidOrder(paymentDate, 1000.0, QStringLiteral("P1")),
                                                   QStringLiteral("productOrderId"), QStringLiteral("2026102012345")),
                             paidOrder(QStringLiteral("2026-10-20T10:00:00.000+09:00"), 2000.0, QStringLiteral("P2"))},
                            false),
                 testDayStart(), kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5)), seenPackageNumbers, hourBins,
                 hasNext, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    double productOrders = 0.0;
    for (const SageSalesBinDto& bin : std::as_const(hourBins)) {
        productOrders += bin.m_productOrders;
    }
    QCOMPARE(productOrders, 1.0);
    QCOMPARE(hourBins.at(10).m_paidProductAmount, 2000.0);
    QCOMPARE(dataCheckNoteTexts(dataCheckNotes),
             QStringList({QStringLiteral("ProductOrderId=2026102012345 | 결제 시각이 조회 구간 밖 — 넣을 칸이 없어 이 "
                                         "상품주문을 건너뜀 | paymentDate=%1")
                              .arg(paymentDate)}));
}

void SageNaverMallSalesSourceTest::fetchHourlySalesSkipsPaymentDateOutsideWindowAndWritesDataCheckLog()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QByteArray page = ordersPage(
        {paidOrder(QStringLiteral("2026-10-18T10:15:00.000+09:00"), 10000.0, QStringLiteral("P1")),
         withProductOrderValue(paidOrder(QStringLiteral("2026-10-17T23:00:00.000+09:00"), 2000.0, QStringLiteral("P2")),
                               QStringLiteral("productOrderId"), QStringLiteral("2026101798765"))},
        false);
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY), okResponse(page)}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(days.size(), 1);
    QCOMPARE(daySum(days.at(0)).m_productOrders, 1.0);
    QCOMPARE(days.at(0).m_hourBins.at(10).m_paidProductAmount, 10000.0);
    QCOMPARE(dataCheckLogLinesWithoutTime(dataCheckLog),
             QStringList({QStringLiteral("NAVER | ProductOrderId=2026101798765 | 결제 시각이 조회 구간 밖 — 넣을 칸이 "
                                         "없어 이 상품주문을 건너뜀 | paymentDate=2026-10-17T23:00:00.000+09:00")}));
}

void SageNaverMallSalesSourceTest::addProductOrdersAcceptsPaymentDateOnWindowEdges()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(
                 ordersPage({paidOrder(QStringLiteral("2026-10-20T00:00:00.000+09:00"), 1000.0, QStringLiteral("P1")),
                             paidOrder(QStringLiteral("2026-10-20T14:32:05.000+09:00"), 2000.0, QStringLiteral("P2"))},
                            false),
                 testDayStart(), kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5)), seenPackageNumbers, hourBins,
                 hasNext, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(hourBins.at(0).m_paidProductAmount, 1000.0);
    QCOMPARE(hourBins.at(14).m_paidProductAmount, 2000.0);
}

void SageNaverMallSalesSourceTest::addProductOrdersFailsWhenBodyIsNotJson()
{
    QSet<QString> seenPackageNumbers;
    QList<SageSalesBinDto> hourBins = emptyHourBins();
    bool hasNext = false;
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(QByteArray("<html>busy</html>"), testDayStart(), testDayEnd(),
                                                        seenPackageNumbers, hourBins, hasNext, dataCheckNotes, error));

    QCOMPARE(error.m_cause, QStringLiteral("네이버 주문 응답을 읽을 수 없습니다."));
    QVERIFY(error.m_detail.isEmpty());
    QCOMPARE(error.m_serverResponse, QStringLiteral("<html>busy</html>"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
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
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(body, testDayStart(), testDayEnd(), seenPackageNumbers,
                                                        hourBins, hasNext, dataCheckNotes, error));

    QCOMPARE(error.m_cause, QStringLiteral("네이버 주문 응답을 읽을 수 없습니다."));
    QCOMPARE(error.m_serverResponse, QString::fromUtf8(body));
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
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY(!SageNaverMallSalesSource::addProductOrders(ordersPage({withProductOrderValue(order, key, value)}, false),
                                                        testDayStart(), testDayEnd(), seenPackageNumbers, hourBins,
                                                        hasNext, dataCheckNotes, error));

    QCOMPARE(causeThenDetail(error),
             QStringLiteral("네이버 상품주문의 금액을 읽을 수 없습니다. Key=%1 Value=%2").arg(key, shownValue));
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
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    SageMallFetchErrorDto error;

    QVERIFY2(SageNaverMallSalesSource::addProductOrders(ordersPage({collectOrder}, false), testDayStart(), testDayEnd(),
                                                        seenPackageNumbers, hourBins, hasNext, dataCheckNotes, error),
             qPrintable(causeThenDetail(error)));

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

void SageNaverMallSalesSourceTest::dayWindowEndIsUntilForToday()
{
    QCOMPARE(dayWindowEnd(QDate(2026, 10, 20), testUntil()), kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5)));
    QCOMPARE(dayWindowEnd(QDate(2026, 10, 20), QDateTime(QDate(2026, 10, 20), QTime(5, 32, 5), QTimeZone::UTC)),
             kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5)));
}

void SageNaverMallSalesSourceTest::dayWindowEndIsDayEndForPastDay()
{
    QCOMPARE(dayWindowEnd(QDate(2026, 10, 19), testUntil()), kstDateTime(QDate(2026, 10, 19), QTime(23, 59, 59, 999)));
}

void SageNaverMallSalesSourceTest::dayWindowEndIsBeforeDayStartRightAfterMidnight()
{
    const QDateTime windowEnd = dayWindowEnd(QDate(2026, 10, 20), kstDateTime(QDate(2026, 10, 19), QTime(23, 59, 58)));

    QVERIFY(windowEnd < QDate(2026, 10, 20).startOfDay(kstTimeZone()));
}

void SageNaverMallSalesSourceTest::emptySalesDaysHasZeroHourBinsForEveryDay()
{
    const QList<SageSalesDayDto> days = emptySalesDays(QDate(2026, 10, 19), QDate(2026, 10, 21));

    QCOMPARE(days.size(), 3);
    QCOMPARE(days.at(0).m_date, QDate(2026, 10, 19));
    QCOMPARE(days.at(2).m_date, QDate(2026, 10, 21));
    for (const SageSalesDayDto& day : days) {
        QCOMPARE(day.m_hourBins.size(), 24);
        QCOMPARE(day.m_isVisitorsProvided, false);
        QCOMPARE(daySum(day).m_productOrders, 0.0);
        QCOMPARE(daySum(day).m_paidProductAmount, 0.0);
    }
}

void SageNaverMallSalesSourceTest::emptySalesDaysIsEmptyWhenLastDateIsBeforeFirstDate()
{
    QVERIFY(emptySalesDays(QDate(2026, 10, 20), QDate(2026, 10, 19)).isEmpty());
}

void SageNaverMallSalesSourceTest::salesDayIndexIsDaysFromFirstDay()
{
    const QList<SageSalesDayDto> days = emptySalesDays(QDate(2026, 10, 19), QDate(2026, 10, 21));

    QCOMPARE(salesDayIndex(days, QDate(2026, 10, 19)), 0);
    QCOMPARE(salesDayIndex(days, QDate(2026, 10, 21)), 2);
}

void SageNaverMallSalesSourceTest::salesDayIndexIsNoneOutsideDays()
{
    const QList<SageSalesDayDto> days = emptySalesDays(QDate(2026, 10, 19), QDate(2026, 10, 21));

    QCOMPARE(salesDayIndex(days, QDate(2026, 10, 18)), SAGE_INDEX_NONE);
    QCOMPARE(salesDayIndex(days, QDate(2026, 10, 22)), SAGE_INDEX_NONE);
    QCOMPARE(salesDayIndex({}, QDate(2026, 10, 19)), SAGE_INDEX_NONE);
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
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 19), testUntil()),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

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

void SageNaverMallSalesSourceTest::fetchHourlySalesAsksUntilAsLastDayWindowEnd()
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
             {paidOrder(QStringLiteral("2026-10-18T22:40:00.000+09:00"), 4000.0, QStringLiteral("P0"))}, false)),
         okResponse(
             ordersPage({paidOrder(QStringLiteral("2026-10-19T13:10:00.000+09:00"), 1000.0, QStringLiteral("P1")),
                         paidOrder(QStringLiteral("2026-10-19T14:32:05.000+09:00"), 2000.0, QStringLiteral("P2"))},
                        false))},
        served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY2(source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 19),
                                                   kstDateTime(QDate(2026, 10, 19), QTime(14, 32, 5))),
                                     notCanceled(), days, error),
             qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 3);
    QVERIFY(served.m_requests.at(1).contains("from=2026-10-18T00"));
    QVERIFY(served.m_requests.at(1).contains("to=2026-10-18T23%3A59%3A59.999%2B09%3A00"));
    QVERIFY(served.m_requests.at(2).contains("from=2026-10-19T00"));
    QVERIFY(served.m_requests.at(2).contains("to=2026-10-19T14%3A32%3A05.000%2B09%3A00"));
    QCOMPARE(days.size(), 2);
    QCOMPARE(days.at(0).m_hourBins.at(22).m_paidProductAmount, 4000.0);
    QCOMPARE(days.at(1).m_hourBins.at(13).m_paidProductAmount, 1000.0);
    QCOMPARE(days.at(1).m_hourBins.at(14).m_paidProductAmount, 2000.0);
    QCOMPARE(days.at(1).m_hourBins.at(14).m_productOrders, 1.0);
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
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 19), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("연결 실패 (HTTP 500)"));
    QCOMPARE(error.m_serverResponse, QStringLiteral("oops"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
    QCOMPARE(served.m_connectionCount, 3);
}

void SageNaverMallSalesSourceTest::fetchHourlySalesReportsEmptyHttpFailureBodyAsMissing()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY), httpResponse(QByteArray("403 Forbidden"), QByteArray())},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), testUntil()),
                                     notCanceled(), days, error));

    QVERIFY(error.m_serverResponse.isEmpty());
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Missing);
    QVERIFY(!error.m_serverResponseBytes.has_value());
}

void SageNaverMallSalesSourceTest::fetchHourlySalesMarksBadValueInLongPageAsTooLongWithReceivedBodySize()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QByteArray badPage =
        ordersPage({paidOrder(QStringLiteral("2026-10-18T10:15:00.000+09:00"), 10000.0, QStringLiteral("P1")),
                    paidOrder(QStringLiteral("not-a-date"), 2000.0, QStringLiteral("P2"))},
                   false);
    QVERIFY(QString::fromUtf8(badPage).size() > 300);
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY), okResponse(badPage)}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(error.m_detail, QStringLiteral("Value=not-a-date"));
    QVERIFY(error.m_serverResponse.isEmpty());
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::TooLong);
    QCOMPARE(error.m_serverResponseBytes, std::optional<qint64>(badPage.size()));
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
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(
        hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 19), testUntil()),
        [&served]() { return served.m_connectionCount >= 2; }, days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("요청이 취소되었습니다. Mall=naver"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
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
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), testUntil()),
                                     notCanceled(), days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("연동 정보가 없는 쇼핑몰입니다. Mall=naver"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QCOMPARE(served.m_connectionCount, 0);
}

void SageNaverMallSalesSourceTest::fetchHourlySalesFailsWithoutUntil()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY)}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    QList<SageSalesDayDto> days;
    SageMallFetchErrorDto error;

    QVERIFY(!source.fetchHourlySales(hourlyRequest(QDate(2026, 10, 18), QDate(2026, 10, 18), QDateTime()),
                                     notCanceled(), days, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("받을 끝 시각이 없습니다. Mall=naver"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QVERIFY(days.isEmpty());
    QCOMPARE(served.m_connectionCount, 0);
}

void SageNaverMallSalesSourceTest::accessTokenReuseMsIsExpiresInMinusMargin_data()
{
    QTest::addColumn<QByteArray>("tokenBody");
    QTest::addColumn<qint64>("reuseMs");
    QTest::newRow("three hours") << QByteArray("{\"access_token\":\"t\",\"expires_in\":10800}")
                                 << static_cast<qint64>(10740000);
    QTest::newRow("one second over margin")
        << QByteArray("{\"access_token\":\"t\",\"expires_in\":61}") << static_cast<qint64>(1000);
    QTest::newRow("largest exact json integer")
        << QByteArray("{\"access_token\":\"t\",\"expires_in\":9007199254740991}")
        << static_cast<qint64>(9007199254740931000);
}

void SageNaverMallSalesSourceTest::accessTokenReuseMsIsExpiresInMinusMargin()
{
    QFETCH(QByteArray, tokenBody);
    QFETCH(qint64, reuseMs);

    const std::optional<qint64> actualReuseMs = SageNaverMallSalesSource::accessTokenReuseMs(tokenBody);

    QVERIFY(actualReuseMs.has_value());
    QCOMPARE(actualReuseMs.value(), reuseMs);
}

void SageNaverMallSalesSourceTest::accessTokenReuseMsIsEmptyWhenExpiresInCannotBeReused_data()
{
    QTest::addColumn<QByteArray>("tokenBody");
    QTest::newRow("missing") << QByteArray("{\"access_token\":\"t\"}");
    QTest::newRow("text") << QByteArray("{\"access_token\":\"t\",\"expires_in\":\"10800\"}");
    QTest::newRow("null") << QByteArray("{\"access_token\":\"t\",\"expires_in\":null}");
    QTest::newRow("fraction") << QByteArray("{\"access_token\":\"t\",\"expires_in\":10800.5}");
    QTest::newRow("equal to margin") << QByteArray("{\"access_token\":\"t\",\"expires_in\":60}");
    QTest::newRow("below margin") << QByteArray("{\"access_token\":\"t\",\"expires_in\":59}");
    QTest::newRow("zero") << QByteArray("{\"access_token\":\"t\",\"expires_in\":0}");
    QTest::newRow("negative") << QByteArray("{\"access_token\":\"t\",\"expires_in\":-10800}");
    QTest::newRow("too large for milliseconds")
        << QByteArray("{\"access_token\":\"t\",\"expires_in\":9000000000000000000}");
    QTest::newRow("most negative") << QByteArray("{\"access_token\":\"t\",\"expires_in\":-9223372036854775808}");
    QTest::newRow("not json") << QByteArray("<html>busy</html>");
}

void SageNaverMallSalesSourceTest::accessTokenReuseMsIsEmptyWhenExpiresInCannotBeReused()
{
    QFETCH(QByteArray, tokenBody);

    QVERIFY(!SageNaverMallSalesSource::accessTokenReuseMs(tokenBody).has_value());
}

void SageNaverMallSalesSourceTest::fetchHourlySalesReusesAccessTokenOnNextCall_data()
{
    QTest::addColumn<QByteArray>("tokenBody");
    QTest::newRow("three hours") << SAGE_TEST_TOKEN_BODY;
    QTest::newRow("largest exact json integer")
        << QByteArray("{\"access_token\":\"token-1\",\"expires_in\":9007199254740991}");
}

void SageNaverMallSalesSourceTest::fetchHourlySalesReusesAccessTokenOnNextCall()
{
    QFETCH(QByteArray, tokenBody);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(
        server, {okResponse(tokenBody), okResponse(ordersPage({}, false)), okResponse(ordersPage({}, false))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    SageMallFetchErrorDto error;

    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));
    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 3);
    QCOMPARE(tokenRequestCount(served), 1);
    QVERIFY(served.m_requests.at(2).contains("Authorization: Bearer token-1"));
}

void SageNaverMallSalesSourceTest::fetchHourlySalesRequestsAccessTokenEachCallWithoutExpiresIn()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QByteArray tokenBodyWithoutExpiresIn = QByteArray("{\"access_token\":\"token-1\"}");
    serveResponses(server,
                   {okResponse(tokenBodyWithoutExpiresIn), okResponse(ordersPage({}, false)),
                    okResponse(tokenBodyWithoutExpiresIn), okResponse(ordersPage({}, false))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    SageMallFetchErrorDto error;

    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));
    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 4);
    QCOMPARE(tokenRequestCount(served), 2);
    QVERIFY(served.m_requests.at(2).startsWith("POST /v1/oauth2/token"));
}

void SageNaverMallSalesSourceTest::fetchHourlySalesRequestsAccessTokenAgainAfterReuseExpires()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QByteArray shortLivedTokenBody = QByteArray("{\"access_token\":\"token-1\",\"expires_in\":61}");
    serveResponses(server,
                   {okResponse(shortLivedTokenBody), okResponse(ordersPage({}, false)),
                    okResponse(SAGE_TEST_SECOND_TOKEN_BODY), okResponse(ordersPage({}, false))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    SageMallFetchErrorDto error;

    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));
    QTest::qWait(1200);
    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 4);
    QCOMPARE(tokenRequestCount(served), 2);
    QVERIFY(served.m_requests.at(3).contains("Authorization: Bearer token-2"));
}

void SageNaverMallSalesSourceTest::fetchHourlySalesRequestsAccessTokenAgainWhenKeysChange()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {okResponse(SAGE_TEST_TOKEN_BODY), okResponse(ordersPage({}, false)),
                    okResponse(SAGE_TEST_SECOND_TOKEN_BODY), okResponse(ordersPage({}, false))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    SageMallFetchErrorDto error;

    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));
    QVERIFY(saveNaverKeys(settings, QStringLiteral("client-2")));
    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 4);
    QCOMPARE(tokenRequestCount(served), 2);
    QVERIFY(served.m_requests.at(2).startsWith("POST /v1/oauth2/token"));
    QVERIFY(served.m_requests.at(3).contains("Authorization: Bearer token-2"));
}

void SageNaverMallSalesSourceTest::fetchHourlySalesRenewsRememberedAccessTokenOnceWhenUnauthorized()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {okResponse(SAGE_TEST_TOKEN_BODY), okResponse(ordersPage({}, false)),
                    httpResponse(QByteArray("401 Unauthorized"), QByteArray("{}")),
                    okResponse(SAGE_TEST_SECOND_TOKEN_BODY), okResponse(ordersPage({}, false))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    SageMallFetchErrorDto error;

    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));
    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));

    QCOMPARE(served.m_connectionCount, 5);
    QCOMPARE(tokenRequestCount(served), 2);
    QVERIFY(served.m_requests.at(2).contains("Authorization: Bearer token-1"));
    QVERIFY(served.m_requests.at(3).startsWith("POST /v1/oauth2/token"));
    QVERIFY(served.m_requests.at(4).contains("Authorization: Bearer token-2"));
    QCOMPARE(served.m_requests.at(4).split(' ').value(1), served.m_requests.at(2).split(' ').value(1));
}

void SageNaverMallSalesSourceTest::fetchHourlySalesFailsWhenRenewedAccessTokenIsAlsoUnauthorized()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(saveNaverKeys(settings));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QByteArray unauthorized = httpResponse(QByteArray("401 Unauthorized"), QByteArray("{}"));
    serveResponses(server,
                   {okResponse(SAGE_TEST_TOKEN_BODY), okResponse(ordersPage({}, false)), unauthorized,
                    okResponse(SAGE_TEST_SECOND_TOKEN_BODY), unauthorized, okResponse(SAGE_TEST_TOKEN_BODY)},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(localHost(server), limiter, settings, dataCheckLog);
    SageMallFetchErrorDto error;

    QVERIFY2(fetchPastDay(source, error), qPrintable(causeThenDetail(error)));
    QVERIFY(!fetchPastDay(source, error));

    QCOMPARE(causeThenDetail(error), QStringLiteral("키 또는 인증 정보가 올바르지 않습니다."));
    QCOMPARE(error.m_serverResponse, QStringLiteral("{}"));
    QCOMPARE(served.m_connectionCount, 5);
    QCOMPARE(tokenRequestCount(served), 2);
}

void SageNaverMallSalesSourceTest::visitorsCannotBeProvided()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(SAGE_TEST_UNUSED_HOST, limiter, settings, dataCheckLog);

    QVERIFY(!source.canProvideVisitors());
}

void SageNaverMallSalesSourceTest::allRefundsCanBeDeducted()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallSettingsRepository settings(directory.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallDataCheckLog dataCheckLog(directory.filePath(QStringLiteral("logs")));
    const SageNaverMallSalesSource source(SAGE_TEST_UNUSED_HOST, limiter, settings, dataCheckLog);

    QVERIFY(source.canDeductAllRefunds());
}

QTEST_GUILESS_MAIN(SageNaverMallSalesSourceTest)
#include "SageNaverMallSalesSourceTest.moc"
