#include "infra/mall/SageCoupangConnectionChecker.h"

#include "SageTestMallServer.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QDir>
#include <QFile>
#include <QHostAddress>
#include <QJsonValue>
#include <QList>
#include <QMap>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>
#include <QUrl>

#include <utility>

using SageTestMallServer::httpResponse;
using SageTestMallServer::localHost;
using SageTestMallServer::okResponse;
using SageTestMallServer::requestLines;
using SageTestMallServer::SageTestServedRequests;
using SageTestMallServer::serveResponses;

namespace {

constexpr int SAGE_TEST_CHECK_REQUEST_COUNT = 1;
const QByteArray SAGE_TEST_CHECK_ORDERS_BODY = QByteArray(R"({"code":200,"message":"OK","data":[],"nextToken":""})");

QStringList coupangValues()
{
    return {QStringLiteral("A00012345"), QStringLiteral("access-1"), QStringLiteral("secret-1")};
}

}

class SageCoupangConnectionCheckerTest : public QObject
{
    Q_OBJECT

private slots:
    void buildsOrdersPathAndQuery();
    void signsDateMethodPathAndQuery();
    void authorizationUsesHmacSha256Hex();
    void signedRequestPartsSendSignedQueryAndHeaders();
    void rocketGrowthRequestAddsKoreaMarketToSignedRequest();
    void checkReportsCancelWithoutRequest();
    void checkSavesCredentialsAndProbeFileWhenConnected();
    void checkReportsCancelDuringProbeWithoutProbeFile();
    void checkFailsWithoutSavingWhenOrdersReplyIsNotOrders_data();
    void checkFailsWithoutSavingWhenOrdersReplyIsNotOrders();
    void isSuccessResponseCodeAcceptsOnly200OrMissing_data();
    void isSuccessResponseCodeAcceptsOnly200OrMissing();
    void probeStopsRocketGrowthPagesWhenNextTokenRepeats();
    void probeStopsRocketGrowthPagesWhenNextTokenReturnsToEarlierPage();
    void probeSendsRocketGrowthRequestsThroughRocketGrowthLimiter();
    void probeAsksRocketGrowthLikeSalesSourceAndComparesYesterdayReply();
    void probeCannotCompareOverlapWhenRocketGrowthReplyHasNoData();
    void probeRecordsReturnRequestsWithTimeFrameAndOverlapsWithoutPersonalValues();
    void saveCredentialsWritesFieldValuesToMallSection();
};

void SageCoupangConnectionCheckerTest::buildsOrdersPathAndQuery()
{
    QCOMPARE(SageCoupangConnectionChecker::ordersPath(QStringLiteral("A00012345")),
             QStringLiteral("/v2/providers/openapi/apis/api/v5/vendors/A00012345/ordersheets"));
    QCOMPARE(SageCoupangConnectionChecker::ordersQuery(QDate(2024, 11, 4)),
             QStringLiteral("createdAtFrom=2024-11-04%2B09%3A00&createdAtTo=2024-11-04%2B09%3A00"
                            "&status=ACCEPT&maxPerPage=1"));
}

void SageCoupangConnectionCheckerTest::signsDateMethodPathAndQuery()
{
    QCOMPARE(SageCoupangConnectionChecker::signedMessage(QStringLiteral("241105T010203Z"), QStringLiteral("/v2/path"),
                                                         QStringLiteral("a=1&b=2")),
             QStringLiteral("241105T010203ZGET/v2/patha=1&b=2"));
}

void SageCoupangConnectionCheckerTest::authorizationUsesHmacSha256Hex()
{
    const QByteArray authorization = SageCoupangConnectionChecker::authorization(
        QStringLiteral("access-key-1"), QStringLiteral("secret-key-1"), QStringLiteral("241105T010203Z"),
        QStringLiteral("/v2/providers/openapi/apis/api/v5/vendors/A00012345/ordersheets"),
        QStringLiteral("createdAtFrom=2024-11-04&createdAtTo=2024-11-04&status=ACCEPT&maxPerPage=1"));

    QCOMPARE(authorization, QByteArray("CEA algorithm=HmacSHA256, access-key=access-key-1, "
                                       "signed-date=241105T010203Z, "
                                       "signature=bbcb0b8f9caff65e1a8d7edc10322f63aa242c35d02a0185183bfd21d6efadc9"));
}

void SageCoupangConnectionCheckerTest::signedRequestPartsSendSignedQueryAndHeaders()
{
    const SageCoupangCredentials credentials{QStringLiteral("A00012345"), QStringLiteral("access-key-1"),
                                             QStringLiteral("secret-key-1")};
    const QString path = QStringLiteral("/v2/providers/openapi/apis/api/v5/vendors/A00012345/ordersheets");
    const QString query = QStringLiteral("createdAtFrom=2024-11-04%2B09%3A00&createdAtTo=2024-11-04%2B09%3A00"
                                         "&status=ACCEPT&maxPerPage=1");

    const SageCoupangSignedRequestParts parts =
        SageCoupangConnectionChecker::signedRequestParts(SAGE_COUPANG_API_HOST, credentials, path, query);

    QCOMPARE(parts.m_url.scheme(), QStringLiteral("https"));
    QCOMPARE(parts.m_url.host(), QStringLiteral("api-gateway.coupang.com"));
    QCOMPARE(parts.m_url.path(QUrl::FullyEncoded), path);
    QCOMPARE(parts.m_url.query(QUrl::FullyEncoded), query);

    const QList<std::pair<QByteArray, QByteArray>>& headers = parts.m_headers;
    QCOMPARE(headers.size(), 3);
    QCOMPARE(headers.at(0).first, QByteArray("Authorization"));
    QCOMPARE(headers.at(1), std::make_pair(QByteArray("Content-Type"), QByteArray("application/json;charset=UTF-8")));
    QCOMPARE(headers.at(2), std::make_pair(QByteArray("X-Requested-By"), QByteArray("A00012345")));

    static thread_local const QRegularExpression signedDatePattern(QStringLiteral("signed-date=([^,]+),"));
    const QRegularExpressionMatch signedDateMatch = signedDatePattern.match(QString::fromLatin1(headers.at(0).second));
    QVERIFY(signedDateMatch.hasMatch());
    QCOMPARE(headers.at(0).second,
             SageCoupangConnectionChecker::authorization(QStringLiteral("access-key-1"), QStringLiteral("secret-key-1"),
                                                         signedDateMatch.captured(1), path, query));
}

void SageCoupangConnectionCheckerTest::rocketGrowthRequestAddsKoreaMarketToSignedRequest()
{
    const SageCoupangCredentials credentials{QStringLiteral("A00012345"), QStringLiteral("access-key-1"),
                                             QStringLiteral("secret-key-1")};
    const QString path = SageCoupangConnectionChecker::rocketGrowthOrdersPath(credentials.m_vendorId);
    const QString query = QStringLiteral("paidDateFrom=20261020&paidDateTo=20261021");

    const QNetworkRequest request =
        SageCoupangConnectionChecker::rocketGrowthRequest(SAGE_COUPANG_API_HOST, credentials, path, query);

    QCOMPARE(path, QStringLiteral("/v2/providers/rg_open_api/apis/api/v1/vendors/A00012345/rg/orders"));
    QCOMPARE(request.url().query(QUrl::FullyEncoded), query);
    QCOMPARE(request.rawHeader(QByteArray("X-MARKET")), QByteArray("KR"));
    QCOMPARE(request.rawHeader(QByteArray("X-Requested-By")), QByteArray("A00012345"));
    QVERIFY(request.rawHeader(QByteArray("Authorization")).startsWith("CEA algorithm=HmacSHA256"));
}

void SageCoupangConnectionCheckerTest::checkReportsCancelWithoutRequest()
{
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageMallSettingsRepository settingsRepository{QString()};
    const SageCoupangConnectionChecker checker{SAGE_COUPANG_API_HOST, QString(), limiter, limiter, settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(
        {QStringLiteral("A00012345"), QStringLiteral("access-1"), QStringLiteral("secret-1")}, []() { return true; },
        probeFile, credentialsSave, error));
    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=coupang"));
    QVERIFY(!probeFile.m_isSaved);
    QVERIFY(!credentialsSave.m_isSaved);
}

void SageCoupangConnectionCheckerTest::checkSavesCredentialsAndProbeFileWhenConnected()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_CHECK_ORDERS_BODY), okResponse(QByteArray("{}"))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, limiter,
                                               settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(
        checker.check(coupangValues(), []() { return false; }, probeFile, credentialsSave, error), qPrintable(error));

    QVERIFY(served.m_requests.at(0).startsWith(
        "GET /v2/providers/openapi/apis/api/v5/vendors/A00012345/ordersheets?createdAtFrom="));
    QVERIFY(served.m_requests.at(0).contains("X-Requested-By: A00012345"));
    QVERIFY(served.m_connectionCount > SAGE_TEST_CHECK_REQUEST_COUNT);
    QVERIFY2(credentialsSave.m_isSaved, qPrintable(credentialsSave.m_error));
    QCOMPARE(settingsRepository.credential(SageMall::Coupang, QStringLiteral("vendor_id")).value(),
             QStringLiteral("A00012345"));
    QCOMPARE(settingsRepository.credential(SageMall::Coupang, QStringLiteral("secret_key")).value(),
             QStringLiteral("secret-1"));
    QVERIFY(settingsRepository.credential(SageMall::Coupang, QStringLiteral("connection_checked_at")).has_value());
    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
    QCOMPARE(QDir(probeDir.path()).entryList(QDir::Files), QStringList{probeFile.m_fileName});
}

void SageCoupangConnectionCheckerTest::checkReportsCancelDuringProbeWithoutProbeFile()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_CHECK_ORDERS_BODY), okResponse(QByteArray("{}"))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, limiter,
                                               settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(
        coupangValues(), [&served]() { return served.m_connectionCount > SAGE_TEST_CHECK_REQUEST_COUNT; }, probeFile,
        credentialsSave, error));

    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=coupang"));
    QVERIFY(served.m_connectionCount > SAGE_TEST_CHECK_REQUEST_COUNT);
    QVERIFY(!probeFile.m_isSaved);
    QVERIFY(QDir(probeDir.path()).entryList(QDir::Files).isEmpty());
    QVERIFY2(credentialsSave.m_isSaved, qPrintable(credentialsSave.m_error));
    QCOMPARE(settingsRepository.credential(SageMall::Coupang, QStringLiteral("vendor_id")).value(),
             QStringLiteral("A00012345"));
}

void SageCoupangConnectionCheckerTest::checkFailsWithoutSavingWhenOrdersReplyIsNotOrders_data()
{
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("expectedError");

    QTest::newRow("no data") << QByteArray("{}") << QStringLiteral("쿠팡 발주서 응답을 읽을 수 없습니다. Body={}");
    QTest::newRow("data object") << QByteArray(R"({"code":200,"data":{}})")
                                 << QStringLiteral(
                                        "쿠팡 발주서 응답을 읽을 수 없습니다. Body={\"code\":200,\"data\":{}}");
    QTest::newRow("html") << QByteArray("<html>ok</html>")
                          << QStringLiteral("쿠팡 발주서 응답을 읽을 수 없습니다. Body=<html>ok</html>");
    QTest::newRow("error code") << QByteArray(R"({"code":"ERROR","message":"x","data":[]})")
                                << QStringLiteral(
                                       "쿠팡 응답의 결과 코드가 성공이 아닙니다. Key=code Value=ERROR (string) "
                                       "Body={\"code\":\"ERROR\",\"message\":\"x\",\"data\":[]}");
}

void SageCoupangConnectionCheckerTest::checkFailsWithoutSavingWhenOrdersReplyIsNotOrders()
{
    QFETCH(QByteArray, body);
    QFETCH(QString, expectedError);
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(body), okResponse(SAGE_TEST_CHECK_ORDERS_BODY)}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, limiter,
                                               settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(coupangValues(), []() { return false; }, probeFile, credentialsSave, error));

    QCOMPARE(error, expectedError);
    QCOMPARE(served.m_connectionCount, SAGE_TEST_CHECK_REQUEST_COUNT);
    QVERIFY(!credentialsSave.m_isSaved);
    QVERIFY(!settingsRepository.credential(SageMall::Coupang, QStringLiteral("vendor_id")).has_value());
    QVERIFY(!probeFile.m_isSaved);
}

void SageCoupangConnectionCheckerTest::isSuccessResponseCodeAcceptsOnly200OrMissing_data()
{
    QTest::addColumn<QJsonValue>("code");
    QTest::addColumn<bool>("isSuccess");

    QTest::newRow("missing") << QJsonValue(QJsonValue::Undefined) << true;
    QTest::newRow("number 200") << QJsonValue(200) << true;
    QTest::newRow("text 200") << QJsonValue(QStringLiteral("200")) << true;
    QTest::newRow("number 400") << QJsonValue(400) << false;
    QTest::newRow("number 500") << QJsonValue(500) << false;
    QTest::newRow("text SUCCESS") << QJsonValue(QStringLiteral("SUCCESS")) << false;
    QTest::newRow("text ERROR") << QJsonValue(QStringLiteral("ERROR")) << false;
    QTest::newRow("null") << QJsonValue(QJsonValue::Null) << false;
    QTest::newRow("true") << QJsonValue(true) << false;
    QTest::newRow("number 200.5") << QJsonValue(200.5) << false;
}

void SageCoupangConnectionCheckerTest::isSuccessResponseCodeAcceptsOnly200OrMissing()
{
    QFETCH(QJsonValue, code);
    QFETCH(bool, isSuccess);

    QCOMPARE(SageCoupangConnectionChecker::isSuccessResponseCode(code), isSuccess);
}

void SageCoupangConnectionCheckerTest::probeStopsRocketGrowthPagesWhenNextTokenRepeats()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = {okResponse(SAGE_TEST_CHECK_ORDERS_BODY)};
    responses.append(QList<QByteArray>(5, okResponse(QByteArray("{}"))));
    responses.append(QList<QByteArray>(3, okResponse(QByteArray(R"({"code":200,"data":[],"nextToken":"rg-2"})"))));
    responses.append(okResponse(SAGE_TEST_CHECK_ORDERS_BODY));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, limiter,
                                               settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(
        checker.check(coupangValues(), []() { return false; }, probeFile, credentialsSave, error), qPrintable(error));

    const QList<QByteArray> lines = requestLines(served);
    QCOMPARE(lines.at(7).contains("&nextToken=rg-2"), true);
    QCOMPARE(lines.at(8).contains("&nextToken="), false);
    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
    QFile file(QDir(probeDir.path()).filePath(probeFile.m_fileName));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString content = QString::fromUtf8(file.readAll());
    QVERIFY2(content.contains(QStringLiteral(
                 " · 2쪽: 쿠팡 응답의 다음 쪽 값을 이번 조회에서 이미 보냈습니다. Key=nextToken Value=rg-2")),
             qPrintable(content));
}

void SageCoupangConnectionCheckerTest::probeStopsRocketGrowthPagesWhenNextTokenReturnsToEarlierPage()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = {okResponse(SAGE_TEST_CHECK_ORDERS_BODY)};
    responses.append(QList<QByteArray>(5, okResponse(QByteArray("{}"))));
    responses.append(okResponse(QByteArray(R"({"code":200,"data":[],"nextToken":"rg-2"})")));
    responses.append(okResponse(QByteArray(R"({"code":200,"data":[],"nextToken":"rg-3"})")));
    responses.append(okResponse(QByteArray(R"({"code":200,"data":[],"nextToken":"rg-2"})")));
    responses.append(okResponse(SAGE_TEST_CHECK_ORDERS_BODY));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, limiter,
                                               settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(
        checker.check(coupangValues(), []() { return false; }, probeFile, credentialsSave, error), qPrintable(error));

    const QList<QByteArray> lines = requestLines(served);
    QCOMPARE(lines.at(7).contains("&nextToken=rg-2"), true);
    QCOMPARE(lines.at(8).contains("&nextToken=rg-3"), true);
    QCOMPARE(lines.at(9).contains("&nextToken="), false);
    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
    QFile file(QDir(probeDir.path()).filePath(probeFile.m_fileName));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString content = QString::fromUtf8(file.readAll());
    QVERIFY2(content.contains(QStringLiteral(
                 " · 3쪽: 쿠팡 응답의 다음 쪽 값을 이번 조회에서 이미 보냈습니다. Key=nextToken Value=rg-2")),
             qPrintable(content));
}

void SageCoupangConnectionCheckerTest::probeSendsRocketGrowthRequestsThroughRocketGrowthLimiter()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(QByteArray(R"({"data":[],"nextToken":""})"))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    SageMallRequestLimiter rocketGrowthLimiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    rocketGrowthLimiter.holdTurnsUntil(SageMall::Coupang, QDeadlineTimer(SAGE_MALL_RETRY_WAIT_MAX_MS * 4));
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, rocketGrowthLimiter,
                                               settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(
        checker.check(coupangValues(), []() { return false; }, probeFile, credentialsSave, error), qPrintable(error));

    QVERIFY(served.m_connectionCount > SAGE_TEST_CHECK_REQUEST_COUNT);
    for (const QByteArray& request : std::as_const(served.m_requests)) {
        QVERIFY2(!request.contains("/rg/orders?"), request.constData());
    }
    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
    QFile file(QDir(probeDir.path()).filePath(probeFile.m_fileName));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString content = QString::fromUtf8(file.readAll());
    QVERIFY2(content.contains(QStringLiteral("로켓그로스 주문 (")), qPrintable(content));
    QVERIFY2(content.contains(QStringLiteral("요청 제한으로 ")), qPrintable(content));
}

void SageCoupangConnectionCheckerTest::probeAsksRocketGrowthLikeSalesSourceAndComparesYesterdayReply()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    const QDate today = currentKstDateTime().date();
    const QDate yesterday = today.addDays(-1);
    const qint64 yesterdayNight = QDateTime(yesterday, QTime(23, 30), kstTimeZone()).toMSecsSinceEpoch();
    const qint64 todayMorning = QDateTime(today, QTime(0, 10), kstTimeZone()).toMSecsSinceEpoch();
    QList<QByteArray> responses = {okResponse(SAGE_TEST_CHECK_ORDERS_BODY)};
    responses.append(QList<QByteArray>(5, okResponse(QByteArray("{}"))));
    responses.append(okResponse(QByteArray(R"({"code":200,"data":[],"nextToken":null})")));
    responses.append(
        okResponse(QString::fromLatin1(R"({"code":200,"data":[)"
                                       R"({"orderId":31000000001,"paidAt":%1,"orderItems":[{"vendorItemId":70001},)"
                                       R"({"vendorItemId":70001}]},)"
                                       R"({"orderId":31000000002,"paidAt":%2,"orderItems":[{"vendorItemId":70002}]}],)"
                                       R"("nextToken":null})")
                       .arg(yesterdayNight)
                       .arg(todayMorning)
                       .toLatin1()));
    responses.append(okResponse(QByteArray(R"({"code":"SUCCESS","message":"no data"})")));
    responses.append(
        QList<QByteArray>(6, okResponse(QByteArray(R"({"data":[{"orderId":31000000001}],"nextToken":""})"))));
    responses.append(okResponse(QByteArray(R"({"code":200,"data":[],"nextToken":""})")));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, limiter,
                                               settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(
        checker.check(coupangValues(), []() { return false; }, probeFile, credentialsSave, error), qPrintable(error));

    const QByteArray rocketGrowth =
        QByteArray("GET /v2/providers/rg_open_api/apis/api/v1/vendors/A00012345/rg/orders?paidDateFrom=");
    const QList<QByteArray> lines = requestLines(served);
    QCOMPARE(
        lines.mid(6, 3),
        QList<QByteArray>({rocketGrowth + yesterday.toString(QStringLiteral("yyyyMMdd")).toLatin1() +
                               "&paidDateTo=" + yesterday.toString(QStringLiteral("yyyyMMdd")).toLatin1() + " HTTP/1.1",
                           rocketGrowth + yesterday.toString(QStringLiteral("yyyyMMdd")).toLatin1() +
                               "&paidDateTo=" + today.toString(QStringLiteral("yyyyMMdd")).toLatin1() + " HTTP/1.1",
                           rocketGrowth + today.toString(QStringLiteral("yyyyMMdd")).toLatin1() + "&paidDateTo=" +
                               today.addDays(1).toString(QStringLiteral("yyyyMMdd")).toLatin1() + " HTTP/1.1"}));
    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
    QFile file(QDir(probeDir.path()).filePath(probeFile.m_fileName));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString content = QString::fromUtf8(file.readAll());
    const QString yesterdayDay = yesterday.toString(QStringLiteral("yyyyMMdd"));
    const QString todayDay = today.toString(QStringLiteral("yyyyMMdd"));
    QVERIFY2(content.contains(QStringLiteral("paidDateFrom=%1 paidDateTo=%1 (어제 하루를 시작 · 끝 같은 날로): "
                                             "HTTP 200 · 건수 0 · paidAt(KST) 날짜별 없음")
                                  .arg(yesterdayDay)),
             qPrintable(content));
    QVERIFY(content.contains(
        QStringLiteral("paidDateFrom=%1 paidDateTo=%2 (매출 소스가 어제를 받을 때의 모양): "
                       "HTTP 200 · 건수 2 · paidAt(KST) 날짜별 %3 1건, %4 1건 · "
                       "한 응답 안에서 같은 orderId+vendorItemId 키가 다시 나온 수 1")
            .arg(yesterdayDay, todayDay, yesterday.toString(Qt::ISODate), today.toString(Qt::ISODate))));
    QVERIFY(content.contains(QStringLiteral("paidDateFrom=%1 paidDateTo=%2 (매출 소스가 「오늘」을 받을 때의 모양 · "
                                            "끝이 내일): HTTP 200 · data 배열 없음 · 최상위 필드 code, message")
                                 .arg(todayDay, today.addDays(1).toString(QStringLiteral("yyyyMMdd")))));
    QVERIFY(content.contains(QStringLiteral("로켓그로스 · 발주서 주문번호 겹침 (로켓그로스는 paidDateFrom=%1 "
                                            "paidDateTo=%2 응답 모든 쪽의 주문 · 발주서는 매출 소스와 같은 %3 ~ %4 "
                                            "조회): 로켓그로스 2건 · 발주서 1건 · 겹침 1건")
                                 .arg(yesterdayDay, todayDay, yesterday.addDays(-1).toString(Qt::ISODate),
                                      yesterday.toString(Qt::ISODate))));
}

void SageCoupangConnectionCheckerTest::probeCannotCompareOverlapWhenRocketGrowthReplyHasNoData()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_CHECK_ORDERS_BODY), okResponse(QByteArray("{}"))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, limiter,
                                               settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(
        checker.check(coupangValues(), []() { return false; }, probeFile, credentialsSave, error), qPrintable(error));

    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
    QFile file(QDir(probeDir.path()).filePath(probeFile.m_fileName));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString content = QString::fromUtf8(file.readAll());
    const QStringList contentLines = content.split(QStringLiteral("\n"));
    QStringList overlapLines;
    for (const QString& line : contentLines) {
        if (line.startsWith(QStringLiteral("로켓그로스 · 발주서 주문번호 겹침 ("))) {
            overlapLines.append(line);
        }
    }
    QCOMPARE(overlapLines.size(), 1);
    QVERIFY2(overlapLines.constFirst().endsWith(QStringLiteral("): 비교 불가")), qPrintable(overlapLines.constFirst()));
}

void SageCoupangConnectionCheckerTest::probeRecordsReturnRequestsWithTimeFrameAndOverlapsWithoutPersonalValues()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    QList<QByteArray> responses = {okResponse(SAGE_TEST_CHECK_ORDERS_BODY)};
    responses.append(QList<QByteArray>(5, okResponse(QByteArray("{}"))));
    responses.append(okResponse(QByteArray(R"({"code":200,"data":[],"nextToken":null})")));
    responses.append(
        okResponse(QByteArray(R"({"code":200,"data":[{"orderId":31000000001,"paidAt":1,"orderItems":[]},)"
                              R"({"orderId":31000000002,"paidAt":1,"orderItems":[]}],"nextToken":null})")));
    responses.append(okResponse(QByteArray(R"({"code":200,"data":[],"nextToken":null})")));
    responses.append(
        QList<QByteArray>(6, okResponse(QByteArray(R"({"data":[{"orderId":9100000001}],"nextToken":""})"))));
    responses.append(okResponse(QByteArray(R"({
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
    })")));
    responses.append(QList<QByteArray>(2, httpResponse(QByteArray("500 Internal Server Error"), QByteArray("oops"))));
    responses.append(QList<QByteArray>(3, okResponse(QByteArray(R"({"code":200,"data":[],"nextToken":""})"))));
    serveResponses(server, responses, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, limiter,
                                               settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(
        checker.check(coupangValues(), []() { return false; }, probeFile, credentialsSave, error), qPrintable(error));

    QCOMPARE(served.m_connectionCount, 22);
    const QDate today = currentKstDateTime().date();
    const QByteArray timeFrame = QByteArray("GET /v2/providers/openapi/apis/api/v6/vendors/A00012345/returnRequests?"
                                            "searchType=timeFrame&createdAtFrom=") +
                                 today.addDays(-7).toString(Qt::ISODate).toLatin1() +
                                 "T00%3A00&createdAtTo=" + today.toString(Qt::ISODate).toLatin1() + "T00%3A00&";
    const QList<QByteArray> lines = requestLines(served);
    const QByteArray oneDayTimeFrame =
        QByteArray("GET /v2/providers/openapi/apis/api/v6/vendors/A00012345/returnRequests?"
                   "searchType=timeFrame&createdAtFrom=") +
        today.addDays(-1).toString(Qt::ISODate).toLatin1() +
        "T00%3A00&createdAtTo=" + today.toString(Qt::ISODate).toLatin1() + "T00%3A00&";
    QCOMPARE(lines.mid(15),
             QList<QByteArray>({timeFrame + "cancelType=CANCEL HTTP/1.1", timeFrame + "status=RU HTTP/1.1",
                                timeFrame + "status=RU HTTP/1.1", timeFrame + "status=UC HTTP/1.1",
                                timeFrame + "status=CC HTTP/1.1", timeFrame + "status=PR HTTP/1.1",
                                oneDayTimeFrame + "cancelType=CANCEL HTTP/1.1"}));
    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
    QFile file(QDir(probeDir.path()).filePath(probeFile.m_fileName));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString content = QString::fromUtf8(file.readAll());
    const QString yesterday = today.addDays(-1).toString(Qt::ISODate);
    QVERIFY2(content.contains(QStringLiteral("반품 · 취소 목록 cancelType=CANCEL (")), qPrintable(content));
    QVERIFY(content.contains(QStringLiteral("다음 쪽 없음(timeFrame)이라 건수가 잘렸는지 모름")));
    QVERIFY(content.contains(
        QStringLiteral("HTTP 200 · 건수 3 · 로켓그로스 paidDateFrom=%1 paidDateTo=%2 응답 주문번호 "
                       "겹침 1 · 발주서 %3 ~ %4 조회 주문번호 겹침 1")
            .arg(today.addDays(-1).toString(QStringLiteral("yyyyMMdd")), today.toString(QStringLiteral("yyyyMMdd")),
                 today.addDays(-2).toString(Qt::ISODate), yesterday)));
    QVERIFY(content.contains(QStringLiteral("status=RU (")));
    QVERIFY(content.contains(QStringLiteral("HTTP 500 · 오류 응답 oops")));
    const QString weekRange = QStringLiteral("(%1T00:00 ~ %2T00:00)")
                                  .arg(today.addDays(-7).toString(Qt::ISODate), today.toString(Qt::ISODate));
    const QString dayRange = QStringLiteral("(%1T00:00 ~ %2T00:00)").arg(yesterday, today.toString(Qt::ISODate));
    QVERIFY(
        content.contains(QStringLiteral("반품 · 취소 목록 cancelType=CANCEL %1 · 첫 건 필드 이름: ").arg(weekRange)));
    QVERIFY(content.contains(QStringLiteral("returnItems[].vendorItemId")));
    QVERIFY(content.contains(QStringLiteral("반품 · 취소 목록 status=PR %1 · 첫 건 필드 이름: 없음").arg(weekRange)));
    QVERIFY(
        content.contains(QStringLiteral("반품 · 취소 목록 cancelType=CANCEL (%1T00:00 ~ %2T00:00, searchType=timeFrame")
                             .arg(yesterday, today.toString(Qt::ISODate))));
    QVERIFY(content.contains(
        QStringLiteral("반품 · 취소 목록 cancelType=CANCEL %1 · 첫 건 필드 이름: 없음").arg(dayRange)));
    QVERIFY(!content.contains(QStringLiteral("홍길동")));
    QVERIFY(!content.contains(QStringLiteral("010-1234-5678")));
    QVERIFY(!content.contains(QStringLiteral("서울특별시")));
}

void SageCoupangConnectionCheckerTest::saveCredentialsWritesFieldValuesToMallSection()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageCoupangConnectionChecker checker{SAGE_COUPANG_API_HOST, QString(), limiter, limiter, settingsRepository};
    QString error;

    QVERIFY2(checker.saveCredentials(
                 {QStringLiteral("A00012345"), QStringLiteral("access-1"), QStringLiteral("secret-1")}, error),
             qPrintable(error));

    QCOMPARE(settingsRepository.credential(SageMall::Coupang, QStringLiteral("vendor_id")).value(),
             QStringLiteral("A00012345"));
    QCOMPARE(settingsRepository.credential(SageMall::Coupang, QStringLiteral("access_key")).value(),
             QStringLiteral("access-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Coupang, QStringLiteral("secret_key")).value(),
             QStringLiteral("secret-1"));
}

QTEST_GUILESS_MAIN(SageCoupangConnectionCheckerTest)
#include "SageCoupangConnectionCheckerTest.moc"
