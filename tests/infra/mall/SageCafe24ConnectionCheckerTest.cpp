#include "infra/mall/SageCafe24ConnectionChecker.h"

#include "SageTestMallFile.h"
#include "SageTestMallServer.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageCafe24AccessTokenSource.h"
#include "infra/mall/SageCafe24MallSalesSource.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QHostAddress>
#include <QIODevice>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QUrlQuery>

using SageTestMallFile::writeIni;
using SageTestMallServer::httpResponse;
using SageTestMallServer::localAnalyticsApiUrl;
using SageTestMallServer::localApiUrl;
using SageTestMallServer::okResponse;
using SageTestMallServer::requestLines;
using SageTestMallServer::SageTestServedRequests;
using SageTestMallServer::serveResponses;

namespace {

const QByteArray SAGE_TEST_TOKEN_BODY =
    QByteArray("{\"access_token\":\"access-1\",\"expires_at\":\"2026-11-17T14:00:00.000\","
               "\"issued_at\":\"2026-11-17T12:00:00.000\",\"refresh_token\":\"refresh-1\","
               "\"refresh_token_expires_at\":\"2026-12-01T12:00:00.000\"}");
constexpr int SAGE_TEST_CHECK_REQUEST_COUNT = 2;

QStringList pastedAddressValues()
{
    return {QStringLiteral("myshop"), QStringLiteral("client-1"), QStringLiteral("secret-1"),
            QStringLiteral("https://example.com/cb"), QStringLiteral("https://example.com/cb?code=abc&state=sageremy")};
}

}

class SageCafe24ConnectionCheckerTest : public QObject
{
    Q_OBJECT

private slots:
    void authorizationUrlBuildsCafe24Request();
    void rejectsMallIdThatIsNotHostLabel_data();
    void rejectsMallIdThatIsNotHostLabel();
    void checkRejectsBadMallIdBeforeRequest();
    void checkReportsCancelWithoutRequest();
    void checkSavesCredentialsAndProbeFileWhenConnected();
    void checkReportsCancelDuringProbeWithoutProbeFile();
    void checkProbeAsksPayDateCountForListRangeAndWritesComparison();
    void authorizationCodeReadsPastedAddress();
    void authorizationCodeKeepsPlainCode();
    void saveCredentialsWritesFieldValuesAndRefreshToken();
    void saveCredentialsOverwritesRefreshTokenEveryTime();
    void saveCredentialsKeepsStoredExpiryWhenResponseHasNone_data();
    void saveCredentialsKeepsStoredExpiryWhenResponseHasNone();
    void saveCredentialsFailsWithoutRefreshTokenAndKeepsStoredValues_data();
    void saveCredentialsFailsWithoutRefreshTokenAndKeepsStoredValues();
    void saveCredentialsReportsUnwritableFile();
    void checkWithoutCodeUsesSavedRefreshTokenAndSecret();
    void checkWithoutCodeAndChangedKeysAsksForAllFields();
    void checkWithoutCodeDoesNotUseRejectedRefreshToken();
    void checkWithoutCodeRenewsTokenOnceWhenCountIsUnauthorized();
    void savedConnectionFollowsCafe24Fields();

private:
    static QStringList values(const QString& mallId);
};

QStringList SageCafe24ConnectionCheckerTest::values(const QString& mallId)
{
    return {mallId, QStringLiteral("client-1"), QStringLiteral("secret-1"), QStringLiteral("https://example.com/cb"),
            QStringLiteral("code-1")};
}

void SageCafe24ConnectionCheckerTest::authorizationUrlBuildsCafe24Request()
{
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageMallSettingsRepository settingsRepository{QString()};
    const SageCafe24AccessTokenSource accessTokenSource(SageCafe24ConnectionChecker::apiUrl, limiter,
                                                        settingsRepository);
    const SageCafe24ConnectionChecker checker{SageCafe24ConnectionChecker::apiUrl,
                                              SageCafe24MallSalesSource::analyticsApiUrl,
                                              QString(),
                                              limiter,
                                              accessTokenSource,
                                              settingsRepository};
    QUrl url;
    QString error;

    QVERIFY(checker.authorizationUrl(values(QStringLiteral("myshop")), url, error));

    QCOMPARE(url.scheme(), QStringLiteral("https"));
    QCOMPARE(url.host(), QStringLiteral("myshop.cafe24api.com"));
    QCOMPARE(url.path(), QStringLiteral("/api/v2/oauth/authorize"));
    const QUrlQuery query(url);
    QCOMPARE(query.queryItemValue(QStringLiteral("response_type")), QStringLiteral("code"));
    QCOMPARE(query.queryItemValue(QStringLiteral("client_id")), QStringLiteral("client-1"));
    QCOMPARE(query.queryItemValue(QStringLiteral("state")), QStringLiteral("sageremy"));
    QCOMPARE(query.queryItemValue(QStringLiteral("redirect_uri"), QUrl::FullyDecoded),
             QStringLiteral("https://example.com/cb"));
    QCOMPARE(query.queryItemValue(QStringLiteral("scope"), QUrl::FullyDecoded),
             QStringLiteral("mall.read_order mall.read_analytics"));
    QVERIFY(url.toString(QUrl::FullyEncoded).contains(QStringLiteral("scope=mall.read_order%20mall.read_analytics")));
    QVERIFY(error.isEmpty());
}

void SageCafe24ConnectionCheckerTest::rejectsMallIdThatIsNotHostLabel_data()
{
    QTest::addColumn<QString>("mallId");

    QTest::newRow("empty") << QString();
    QTest::newRow("dot") << QStringLiteral("evil.com");
    QTest::newRow("slash") << QStringLiteral("shop/path");
    QTest::newRow("at") << QStringLiteral("user@shop");
    QTest::newRow("space") << QStringLiteral("my shop");
    QTest::newRow("leading hyphen") << QStringLiteral("-shop");
}

void SageCafe24ConnectionCheckerTest::rejectsMallIdThatIsNotHostLabel()
{
    QFETCH(QString, mallId);
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageMallSettingsRepository settingsRepository{QString()};
    const SageCafe24AccessTokenSource accessTokenSource(SageCafe24ConnectionChecker::apiUrl, limiter,
                                                        settingsRepository);
    const SageCafe24ConnectionChecker checker{SageCafe24ConnectionChecker::apiUrl,
                                              SageCafe24MallSalesSource::analyticsApiUrl,
                                              QString(),
                                              limiter,
                                              accessTokenSource,
                                              settingsRepository};
    QUrl url;
    QString error;

    QVERIFY(!checker.authorizationUrl(values(mallId), url, error));
    QCOMPARE(error, QStringLiteral("쇼핑몰 ID는 영문 · 숫자 · 하이픈(-)만 쓸 수 있습니다."));
}

void SageCafe24ConnectionCheckerTest::checkRejectsBadMallIdBeforeRequest()
{
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageMallSettingsRepository settingsRepository{QString()};
    const SageCafe24AccessTokenSource accessTokenSource(SageCafe24ConnectionChecker::apiUrl, limiter,
                                                        settingsRepository);
    const SageCafe24ConnectionChecker checker{SageCafe24ConnectionChecker::apiUrl,
                                              SageCafe24MallSalesSource::analyticsApiUrl,
                                              QString(),
                                              limiter,
                                              accessTokenSource,
                                              settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(
        values(QStringLiteral("evil.com/x")), []() { return false; }, probeFile, credentialsSave, error));
    QCOMPARE(error, QStringLiteral("쇼핑몰 ID는 영문 · 숫자 · 하이픈(-)만 쓸 수 있습니다."));
    QVERIFY(!probeFile.m_isSaved);
    QVERIFY(!credentialsSave.m_isSaved);
}

void SageCafe24ConnectionCheckerTest::checkReportsCancelWithoutRequest()
{
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageMallSettingsRepository settingsRepository{QString()};
    const SageCafe24AccessTokenSource accessTokenSource(SageCafe24ConnectionChecker::apiUrl, limiter,
                                                        settingsRepository);
    const SageCafe24ConnectionChecker checker{SageCafe24ConnectionChecker::apiUrl,
                                              SageCafe24MallSalesSource::analyticsApiUrl,
                                              QString(),
                                              limiter,
                                              accessTokenSource,
                                              settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(values(QStringLiteral("myshop")), []() { return true; }, probeFile, credentialsSave, error));
    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=cafe24"));
    QVERIFY(!probeFile.m_isSaved);
    QVERIFY(!credentialsSave.m_isSaved);
}

void SageCafe24ConnectionCheckerTest::checkSavesCredentialsAndProbeFileWhenConnected()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY), okResponse(QByteArray("{}"))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource accessTokenSource(localApiUrl(server), limiter, settingsRepository);
    const SageCafe24ConnectionChecker checker{localApiUrl(server), localAnalyticsApiUrl(server),
                                              probeDir.path(),     limiter,
                                              accessTokenSource,   settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(checker.check(
                 pastedAddressValues(), []() { return false; }, probeFile, credentialsSave, error),
             qPrintable(error));

    QVERIFY(served.m_requests.at(0).startsWith("POST /api/v2/oauth/token "));
    QVERIFY(served.m_requests.at(1).startsWith("GET /api/v2/admin/orders/count?"));
    QVERIFY(served.m_requests.at(1).contains("Authorization: Bearer access-1"));
    QVERIFY(served.m_connectionCount > SAGE_TEST_CHECK_REQUEST_COUNT);
    QVERIFY2(credentialsSave.m_isSaved, qPrintable(credentialsSave.m_error));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("mall_id")).value(),
             QStringLiteral("myshop"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("redirect_uri")).value(),
             QStringLiteral("https://example.com/cb"));
    QVERIFY(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("connection_checked_at")).has_value());
    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
    QCOMPARE(QDir(probeDir.path()).entryList(QDir::Files), QStringList{probeFile.m_fileName});
}

void SageCafe24ConnectionCheckerTest::checkReportsCancelDuringProbeWithoutProbeFile()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY), okResponse(QByteArray("{}"))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource accessTokenSource(localApiUrl(server), limiter, settingsRepository);
    const SageCafe24ConnectionChecker checker{localApiUrl(server), localAnalyticsApiUrl(server),
                                              probeDir.path(),     limiter,
                                              accessTokenSource,   settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(
        pastedAddressValues(), [&served]() { return served.m_connectionCount > SAGE_TEST_CHECK_REQUEST_COUNT; },
        probeFile, credentialsSave, error));

    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=cafe24"));
    QVERIFY(served.m_connectionCount > SAGE_TEST_CHECK_REQUEST_COUNT);
    QVERIFY(!probeFile.m_isSaved);
    QVERIFY(QDir(probeDir.path()).entryList(QDir::Files).isEmpty());
    QVERIFY2(credentialsSave.m_isSaved, qPrintable(credentialsSave.m_error));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-1"));
}

void SageCafe24ConnectionCheckerTest::checkProbeAsksPayDateCountForListRangeAndWritesComparison()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const SageMallSettingsRepository settingsRepository(settingsDir.filePath(QStringLiteral("sageremy.ini")));
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {okResponse(SAGE_TEST_TOKEN_BODY),
                    okResponse(QByteArray(R"({"count":1,"orders":[{"order_id":"20261020-0000001","items":[)"
                                          R"({"order_status":"N00"},{"order_status":"C47"},)"
                                          R"({"order_status":"N40"}]}]})"))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource accessTokenSource(localApiUrl(server), limiter, settingsRepository);
    const SageCafe24ConnectionChecker checker{localApiUrl(server), localAnalyticsApiUrl(server),
                                              probeDir.path(),     limiter,
                                              accessTokenSource,   settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(checker.check(
                 pastedAddressValues(), []() { return false; }, probeFile, credentialsSave, error),
             qPrintable(error));

    const QList<QByteArray> lines = requestLines(served);
    qsizetype listIndex = -1;
    for (qsizetype index = 0; index < lines.size(); ++index) {
        if (lines.at(index).startsWith("GET /api/v2/admin/orders?date_type=pay_date&")) {
            listIndex = index;
            break;
        }
    }
    QVERIFY(listIndex >= 0);
    QVERIFY(listIndex + 1 < lines.size());
    const QUrlQuery listQuery(QUrl(QString::fromLatin1(lines.at(listIndex).split(' ').at(1))));
    const QByteArray startDate = listQuery.queryItemValue(QStringLiteral("start_date")).toLatin1();
    const QByteArray endDate = listQuery.queryItemValue(QStringLiteral("end_date")).toLatin1();
    QVERIFY(!startDate.isEmpty());
    QVERIFY(!endDate.isEmpty());
    QCOMPARE(lines.at(listIndex + 1), QByteArray("GET /api/v2/admin/orders/count?date_type=pay_date&start_date=") +
                                          startDate + "&end_date=" + endDate + " HTTP/1.1");
    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
    QFile probeTextFile(QDir(probeDir.path()).filePath(probeFile.m_fileName));
    QVERIFY(probeTextFile.open(QIODevice::ReadOnly));
    const QStringList probeLines = QString::fromUtf8(probeTextFile.readAll()).split(QStringLiteral("\n"));
    QVERIFY(
        probeLines.contains(QStringLiteral("orders/count와 orders 1쪽 (7일 전 ~ 어제 date_type=pay_date): count 1 · "
                                           "목록 order_id 1건(중복 제거) · 목록 덜 참(limit=1000) · 같음")));
    QVERIFY(probeLines.contains(QStringLiteral("orders 1쪽 결제 전 상태(N00, N02) · 입금전취소(C47, C48, C49) 품주 줄: "
                                               "결제 전 1줄 · 입금전취소 1줄 / 전체 3줄")));
}

void SageCafe24ConnectionCheckerTest::authorizationCodeReadsPastedAddress()
{
    QCOMPARE(SageCafe24ConnectionChecker::authorizationCode(
                 QStringLiteral("https://example.com/cb?code=AbC%2B12&state=sageremy")),
             QStringLiteral("AbC+12"));
}

void SageCafe24ConnectionCheckerTest::authorizationCodeKeepsPlainCode()
{
    QCOMPARE(SageCafe24ConnectionChecker::authorizationCode(QStringLiteral("AbC12xyz")), QStringLiteral("AbC12xyz"));
}

void SageCafe24ConnectionCheckerTest::saveCredentialsWritesFieldValuesAndRefreshToken()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageCafe24AccessTokenSource accessTokenSource(SageCafe24ConnectionChecker::apiUrl, limiter,
                                                        settingsRepository);
    const SageCafe24ConnectionChecker checker{SageCafe24ConnectionChecker::apiUrl,
                                              SageCafe24MallSalesSource::analyticsApiUrl,
                                              QString(),
                                              limiter,
                                              accessTokenSource,
                                              settingsRepository};
    QString error;

    QVERIFY2(checker.saveCredentials(values(QStringLiteral("myshop")),
                                     "{\"access_token\":\"access-1\",\"expires_at\":\"2026-11-12T14:00:00.000\","
                                     "\"refresh_token\":\"refresh-1\","
                                     "\"refresh_token_expires_at\":\"2026-11-26T12:00:00.000\"}",
                                     error),
             qPrintable(error));

    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("mall_id")).value(),
             QStringLiteral("myshop"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("client_id")).value(),
             QStringLiteral("client-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("client_secret")).value(),
             QStringLiteral("secret-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token_expires_at")).value(),
             QStringLiteral("2026-11-26T12:00:00.000"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("access_token")).has_value(), false);
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("redirect_uri")).value(),
             QStringLiteral("https://example.com/cb"));
    QVERIFY(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("connection_checked_at")).has_value());
}

void SageCafe24ConnectionCheckerTest::saveCredentialsOverwritesRefreshTokenEveryTime()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageCafe24AccessTokenSource accessTokenSource(SageCafe24ConnectionChecker::apiUrl, limiter,
                                                        settingsRepository);
    const SageCafe24ConnectionChecker checker{SageCafe24ConnectionChecker::apiUrl,
                                              SageCafe24MallSalesSource::analyticsApiUrl,
                                              QString(),
                                              limiter,
                                              accessTokenSource,
                                              settingsRepository};
    QString error;
    QVERIFY2(checker.saveCredentials(values(QStringLiteral("myshop")),
                                     "{\"access_token\":\"access-1\",\"refresh_token\":\"refresh-1\","
                                     "\"refresh_token_expires_at\":\"2026-11-26T12:00:00.000\"}",
                                     error),
             qPrintable(error));

    QVERIFY2(checker.saveCredentials(values(QStringLiteral("myshop")),
                                     "{\"access_token\":\"access-2\",\"refresh_token\":\"refresh-2\","
                                     "\"refresh_token_expires_at\":\"2026-11-27T09:30:00.000\"}",
                                     error),
             qPrintable(error));

    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-2"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token_expires_at")).value(),
             QStringLiteral("2026-11-27T09:30:00.000"));
}

void SageCafe24ConnectionCheckerTest::saveCredentialsKeepsStoredExpiryWhenResponseHasNone_data()
{
    QTest::addColumn<QByteArray>("tokenBody");

    QTest::newRow("missing") << QByteArray("{\"access_token\":\"access-2\",\"refresh_token\":\"refresh-2\"}");
    QTest::newRow("empty") << QByteArray("{\"access_token\":\"access-2\",\"refresh_token\":\"refresh-2\","
                                         "\"refresh_token_expires_at\":\"\"}");
    QTest::newRow("number") << QByteArray("{\"access_token\":\"access-2\",\"refresh_token\":\"refresh-2\","
                                          "\"refresh_token_expires_at\":1209600}");
}

void SageCafe24ConnectionCheckerTest::saveCredentialsKeepsStoredExpiryWhenResponseHasNone()
{
    QFETCH(QByteArray, tokenBody);
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageCafe24AccessTokenSource accessTokenSource(SageCafe24ConnectionChecker::apiUrl, limiter,
                                                        settingsRepository);
    const SageCafe24ConnectionChecker checker{SageCafe24ConnectionChecker::apiUrl,
                                              SageCafe24MallSalesSource::analyticsApiUrl,
                                              QString(),
                                              limiter,
                                              accessTokenSource,
                                              settingsRepository};
    QString error;
    QVERIFY2(checker.saveCredentials(values(QStringLiteral("myshop")),
                                     "{\"access_token\":\"access-1\",\"refresh_token\":\"refresh-1\","
                                     "\"refresh_token_expires_at\":\"2026-11-26T12:00:00.000\"}",
                                     error),
             qPrintable(error));

    QVERIFY2(checker.saveCredentials(values(QStringLiteral("myshop")), tokenBody, error), qPrintable(error));

    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-2"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token_expires_at")).value(),
             QStringLiteral("2026-11-26T12:00:00.000"));
}

void SageCafe24ConnectionCheckerTest::saveCredentialsFailsWithoutRefreshTokenAndKeepsStoredValues_data()
{
    QTest::addColumn<QByteArray>("tokenBody");

    QTest::newRow("missing") << QByteArray("{\"access_token\":\"access-2\","
                                           "\"refresh_token_expires_at\":\"2026-11-27T09:30:00.000\"}");
    QTest::newRow("empty") << QByteArray("{\"access_token\":\"access-2\",\"refresh_token\":\"\","
                                         "\"refresh_token_expires_at\":\"2026-11-27T09:30:00.000\"}");
    QTest::newRow("null") << QByteArray("{\"access_token\":\"access-2\",\"refresh_token\":null,"
                                        "\"refresh_token_expires_at\":\"2026-11-27T09:30:00.000\"}");
    QTest::newRow("number") << QByteArray("{\"access_token\":\"access-2\",\"refresh_token\":12345,"
                                          "\"refresh_token_expires_at\":\"2026-11-27T09:30:00.000\"}");
    QTest::newRow("not json") << QByteArray("refresh_token=refresh-2");
}

void SageCafe24ConnectionCheckerTest::saveCredentialsFailsWithoutRefreshTokenAndKeepsStoredValues()
{
    QFETCH(QByteArray, tokenBody);
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageCafe24AccessTokenSource accessTokenSource(SageCafe24ConnectionChecker::apiUrl, limiter,
                                                        settingsRepository);
    const SageCafe24ConnectionChecker checker{SageCafe24ConnectionChecker::apiUrl,
                                              SageCafe24MallSalesSource::analyticsApiUrl,
                                              QString(),
                                              limiter,
                                              accessTokenSource,
                                              settingsRepository};
    QString error;
    QVERIFY2(checker.saveCredentials(values(QStringLiteral("myshop")),
                                     "{\"access_token\":\"access-1\",\"refresh_token\":\"refresh-1\","
                                     "\"refresh_token_expires_at\":\"2026-11-26T12:00:00.000\"}",
                                     error),
             qPrintable(error));

    QVERIFY(
        !checker.saveCredentials({QStringLiteral("othershop"), QStringLiteral("client-2"), QStringLiteral("secret-2"),
                                  QStringLiteral("https://example.com/cb"), QStringLiteral("code-2")},
                                 tokenBody, error));

    QCOMPARE(error, QStringLiteral("토큰 응답에 refresh_token 값이 없습니다."));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("mall_id")).value(),
             QStringLiteral("myshop"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("client_id")).value(),
             QStringLiteral("client-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("client_secret")).value(),
             QStringLiteral("secret-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token_expires_at")).value(),
             QStringLiteral("2026-11-26T12:00:00.000"));
}

void SageCafe24ConnectionCheckerTest::saveCredentialsReportsUnwritableFile()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString blockerPath = tempDir.filePath(QStringLiteral("blocker"));
    QFile blocker(blockerPath);
    QVERIFY(blocker.open(QIODevice::WriteOnly));
    blocker.close();
    const QString filePath = QDir(blockerPath).filePath(QStringLiteral("sageremy.ini"));
    const SageMallSettingsRepository settingsRepository(filePath);
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageCafe24AccessTokenSource accessTokenSource(SageCafe24ConnectionChecker::apiUrl, limiter,
                                                        settingsRepository);
    const SageCafe24ConnectionChecker checker{SageCafe24ConnectionChecker::apiUrl,
                                              SageCafe24MallSalesSource::analyticsApiUrl,
                                              QString(),
                                              limiter,
                                              accessTokenSource,
                                              settingsRepository};
    QString error;

    QVERIFY(!checker.saveCredentials(values(QStringLiteral("myshop")), "{\"refresh_token\":\"refresh-1\"}", error));

    QCOMPARE(error, QStringLiteral("설정 파일 저장 실패. File=%1").arg(filePath));
}

void SageCafe24ConnectionCheckerTest::checkWithoutCodeUsesSavedRefreshTokenAndSecret()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const QString settingsPath = settingsDir.filePath(QStringLiteral("sageremy.ini"));
    QVERIFY(writeIni(settingsPath, "[cafe24]\nmall_id=myshop\nclient_id=client-1\nclient_secret=secret-1\n"
                                   "refresh_token=refresh-0\n"));
    const SageMallSettingsRepository settingsRepository(settingsPath);
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY), okResponse(QByteArray("{}"))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource accessTokenSource(localApiUrl(server), limiter, settingsRepository);
    const SageCafe24ConnectionChecker checker{localApiUrl(server), localAnalyticsApiUrl(server),
                                              probeDir.path(),     limiter,
                                              accessTokenSource,   settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(checker.check(
                 {QStringLiteral("myshop"), QStringLiteral("client-1"), QString(),
                  QStringLiteral("https://example.com/cb"), QString()},
                 []() { return false; }, probeFile, credentialsSave, error),
             qPrintable(error));

    QVERIFY(served.m_requests.at(0).startsWith("POST /api/v2/oauth/token "));
    QVERIFY(served.m_requests.at(0).contains("Authorization: Basic Y2xpZW50LTE6c2VjcmV0LTE="));
    QVERIFY(served.m_requests.at(1).startsWith("GET /api/v2/admin/orders/count?"));
    QVERIFY(served.m_requests.at(1).contains("Authorization: Bearer access-1"));
    QVERIFY2(credentialsSave.m_isSaved, qPrintable(credentialsSave.m_error));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("client_secret")).value(),
             QStringLiteral("secret-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("redirect_uri")).value(),
             QStringLiteral("https://example.com/cb"));
    QVERIFY(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("connection_checked_at")).has_value());
    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
}

void SageCafe24ConnectionCheckerTest::checkWithoutCodeAndChangedKeysAsksForAllFields()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QString settingsPath = settingsDir.filePath(QStringLiteral("sageremy.ini"));
    QVERIFY(writeIni(settingsPath, "[cafe24]\nmall_id=myshop\nclient_id=client-1\nclient_secret=secret-1\n"
                                   "refresh_token=refresh-0\n"));
    const SageMallSettingsRepository settingsRepository(settingsPath);
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY)}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource accessTokenSource(localApiUrl(server), limiter, settingsRepository);
    const SageCafe24ConnectionChecker checker{
        localApiUrl(server), localAnalyticsApiUrl(server), QString(), limiter, accessTokenSource, settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(
        {QStringLiteral("othershop"), QStringLiteral("client-1"), QString(), QStringLiteral("https://example.com/cb"),
         QString()},
        []() { return false; }, probeFile, credentialsSave, error));

    QCOMPARE(error, QStringLiteral("모든 칸을 입력하세요."));
    QCOMPARE(served.m_connectionCount, 0);
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-0"));
}

void SageCafe24ConnectionCheckerTest::checkWithoutCodeDoesNotUseRejectedRefreshToken()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QString settingsPath = settingsDir.filePath(QStringLiteral("sageremy.ini"));
    QVERIFY(writeIni(settingsPath, "[cafe24]\nmall_id=myshop\nclient_id=client-1\nclient_secret=secret-1\n"
                                   "refresh_token=refresh-0\nrejected_refresh_token_sha256="
                                   "47a07fe72c52e0361b80d253f57f3a288b37c67c516a51a6a3adcda2bbad5b2e\n"));
    const SageMallSettingsRepository settingsRepository(settingsPath);
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {okResponse(SAGE_TEST_TOKEN_BODY)}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource accessTokenSource(localApiUrl(server), limiter, settingsRepository);
    const SageCafe24ConnectionChecker checker{
        localApiUrl(server), localAnalyticsApiUrl(server), QString(), limiter, accessTokenSource, settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(
        {QStringLiteral("myshop"), QStringLiteral("client-1"), QString(), QStringLiteral("https://example.com/cb"),
         QString()},
        []() { return false; }, probeFile, credentialsSave, error));

    QCOMPARE(error, QStringLiteral("모든 칸을 입력하세요."));
    QCOMPARE(served.m_connectionCount, 0);
}

void SageCafe24ConnectionCheckerTest::checkWithoutCodeRenewsTokenOnceWhenCountIsUnauthorized()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QTemporaryDir probeDir;
    QVERIFY(probeDir.isValid());
    const QString settingsPath = settingsDir.filePath(QStringLiteral("sageremy.ini"));
    QVERIFY(writeIni(settingsPath, "[cafe24]\nmall_id=myshop\nclient_id=client-1\nclient_secret=secret-1\n"
                                   "refresh_token=refresh-0\n"));
    const SageMallSettingsRepository settingsRepository(settingsPath);
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {okResponse(SAGE_TEST_TOKEN_BODY), httpResponse(QByteArray("401 Unauthorized"), QByteArray("{}")),
                    okResponse(QByteArray("{\"access_token\":\"access-2\",\"refresh_token\":\"refresh-2\"}")),
                    okResponse(QByteArray("{}"))},
                   served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource accessTokenSource(localApiUrl(server), limiter, settingsRepository);
    const SageCafe24ConnectionChecker checker{localApiUrl(server), localAnalyticsApiUrl(server),
                                              probeDir.path(),     limiter,
                                              accessTokenSource,   settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(checker.check(
                 {QStringLiteral("myshop"), QStringLiteral("client-1"), QString(),
                  QStringLiteral("https://example.com/cb"), QString()},
                 []() { return false; }, probeFile, credentialsSave, error),
             qPrintable(error));

    QVERIFY(served.m_requests.at(1).startsWith("GET /api/v2/admin/orders/count?"));
    QVERIFY(served.m_requests.at(1).contains("Authorization: Bearer access-1"));
    QVERIFY(served.m_requests.at(2).startsWith("POST /api/v2/oauth/token "));
    QVERIFY(served.m_requests.at(3).startsWith("GET /api/v2/admin/orders/count?"));
    QVERIFY(served.m_requests.at(3).contains("Authorization: Bearer access-2"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-2"));
}

void SageCafe24ConnectionCheckerTest::savedConnectionFollowsCafe24Fields()
{
    const QTemporaryDir settingsDir;
    QVERIFY(settingsDir.isValid());
    const QString settingsPath = settingsDir.filePath(QStringLiteral("sageremy.ini"));
    QVERIFY(writeIni(settingsPath, "[cafe24]\nmall_id=myshop\nclient_id=client-1\nclient_secret=secret-1\n"
                                   "redirect_uri=https://example.com/cb\nrefresh_token=refresh-0\n"));
    const SageMallSettingsRepository settingsRepository(settingsPath);
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageCafe24AccessTokenSource accessTokenSource(SageCafe24ConnectionChecker::apiUrl, limiter,
                                                        settingsRepository);
    const SageCafe24ConnectionChecker checker{SageCafe24ConnectionChecker::apiUrl,
                                              SageCafe24MallSalesSource::analyticsApiUrl,
                                              QString(),
                                              limiter,
                                              accessTokenSource,
                                              settingsRepository};

    const SageMallSavedConnectionDto saved = checker.savedConnection();

    QCOMPARE(saved.m_fields.size(), checker.fields().size());
    QCOMPARE(saved.m_fields.at(static_cast<int>(SageCafe24Field::MallId)).m_value, QStringLiteral("myshop"));
    QCOMPARE(saved.m_fields.at(static_cast<int>(SageCafe24Field::ClientId)).m_value, QStringLiteral("client-1"));
    QVERIFY(saved.m_fields.at(static_cast<int>(SageCafe24Field::ClientSecret)).m_isSaved);
    QVERIFY(saved.m_fields.at(static_cast<int>(SageCafe24Field::ClientSecret)).m_value.isEmpty());
    QCOMPARE(saved.m_fields.at(static_cast<int>(SageCafe24Field::RedirectUri)).m_value,
             QStringLiteral("https://example.com/cb"));
    QVERIFY(!saved.m_fields.at(static_cast<int>(SageCafe24Field::AuthorizationCode)).m_isSaved);
    QVERIFY(saved.m_authorizationState == SageMallAuthorizationState::Valid);
}

QTEST_GUILESS_MAIN(SageCafe24ConnectionCheckerTest)
#include "SageCafe24ConnectionCheckerTest.moc"
