#include "infra/mall/SageCafe24AccessTokenSource.h"

#include "SageTestMallFile.h"
#include "SageTestMallSales.h"
#include "SageTestMallServer.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "infra/mall/SageCafe24ConnectionChecker.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QAtomicInt>
#include <QByteArray>
#include <QFile>
#include <QHostAddress>
#include <QIODevice>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QRegularExpression>
#include <QSemaphore>
#include <QString>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QThreadPool>
#include <QUrl>

#include <functional>
#include <optional>

using SageTestMallFile::SAGE_TEST_READ_ONLY_PERMISSIONS;
using SageTestMallFile::SAGE_TEST_WRITE_PERMISSIONS;
using SageTestMallSales::notCanceled;
using SageTestMallServer::httpResponse;
using SageTestMallServer::localApiUrl;
using SageTestMallServer::okResponse;
using SageTestMallServer::SAGE_TEST_UNUSED_HOST;
using SageTestMallServer::SageTestServedRequests;
using SageTestMallServer::serveResponses;

namespace {

constexpr int SAGE_TEST_CONCURRENT_CALL_COUNT = 2;
constexpr int SAGE_TEST_SINGLE_CALL_COUNT = 1;
constexpr int SAGE_TEST_CALLS_DONE_LIMIT_MS = 10000;
constexpr int SAGE_TEST_CANCEL_SEEN_WAIT_MS = SAGE_MALL_CANCEL_POLL_MS * 4;
constexpr int SAGE_TEST_SHORT_REUSE_PASSED_WAIT_MS = 2000;

const QString SAGE_TEST_DOCS_ISSUED_AT = QStringLiteral("2018-01-08T17:15:22.083");
const QString SAGE_TEST_DOCS_EXPIRES_AT = QStringLiteral("2018-01-08T19:15:21.981");
const QString SAGE_TEST_SHORT_ISSUED_AT = QStringLiteral("2026-11-12T12:00:00.000");
const QString SAGE_TEST_SHORT_EXPIRES_AT = QStringLiteral("2026-11-12T12:01:01.000");
const QString SAGE_TEST_STORED_REFRESH_TOKEN_EXPIRES_AT = QStringLiteral("2018-01-20T17:15:22.083");
const QString SAGE_TEST_RENEWED_REFRESH_TOKEN_EXPIRES_AT = QStringLiteral("2018-01-22T17:15:22.083");

QByteArray renewedTokenBody(const QString& accessToken, const QString& refreshToken, const QString& issuedAt,
                            const QString& expiresAt)
{
    const QJsonObject token{{QStringLiteral("access_token"), accessToken},
                            {QStringLiteral("expires_at"), expiresAt},
                            {QStringLiteral("refresh_token"), refreshToken},
                            {QStringLiteral("refresh_token_expires_at"), SAGE_TEST_RENEWED_REFRESH_TOKEN_EXPIRES_AT},
                            {QStringLiteral("issued_at"), issuedAt}};
    return QJsonDocument(token).toJson(QJsonDocument::Compact);
}

QByteArray renewedTokenResponse(const QString& accessToken, const QString& refreshToken)
{
    return okResponse(renewedTokenBody(accessToken, refreshToken, SAGE_TEST_DOCS_ISSUED_AT, SAGE_TEST_DOCS_EXPIRES_AT));
}

QByteArray shortLivedTokenResponse(const QString& accessToken, const QString& refreshToken)
{
    return okResponse(
        renewedTokenBody(accessToken, refreshToken, SAGE_TEST_SHORT_ISSUED_AT, SAGE_TEST_SHORT_EXPIRES_AT));
}

QByteArray renewalForm(const QString& refreshToken)
{
    return QByteArray("grant_type=refresh_token&refresh_token=") + refreshToken.toUtf8();
}

QMap<QString, QString> linkedCredentials()
{
    return {{QStringLiteral("mall_id"), QStringLiteral("myshop")},
            {QStringLiteral("client_id"), QStringLiteral("client-1")},
            {QStringLiteral("client_secret"), QStringLiteral("secret-1")},
            {QStringLiteral("refresh_token"), QStringLiteral("refresh-1")},
            {QStringLiteral("refresh_token_expires_at"), SAGE_TEST_STORED_REFRESH_TOKEN_EXPIRES_AT}};
}

QString storedValue(const SageMallSettingsRepository& settingsRepository, const QString& key)
{
    return settingsRepository.credential(SageMall::Cafe24, key).value_or(QString());
}

QByteArray settingsFileText(const QString& settingsPath)
{
    QFile settingsFile(settingsPath);
    if (!settingsFile.open(QIODevice::ReadOnly)) {
        return {};
    }
    return settingsFile.readAll();
}

}

class SageCafe24AccessTokenSourceTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();
    void accessTokenReuseMsIsLifetimeLessOneMinute_data();
    void accessTokenReuseMsIsLifetimeLessOneMinute();
    void accessTokenReuseMsIsEmptyWhenTimesCannotBeUsed_data();
    void accessTokenReuseMsIsEmptyWhenTimesCannotBeUsed();
    void isInvalidGrantReadsErrorOfBadRequest_data();
    void isInvalidGrantReadsErrorOfBadRequest();
    void accessTokenFailsWithoutKeys();
    void accessTokenFailsWithoutRefreshToken();
    void accessTokenReportsBadMallIdBeforeRequest();
    void accessTokenEndsWhenCanceledBeforeRequest();
    void accessTokenReusesRenewedTokenWithoutSecondRenewal();
    void accessTokenRenewsOnceForConcurrentCalls();
    void accessTokenSavesRenewedRefreshTokenRightAway();
    void accessTokenRenewsWithRenewedRefreshTokenAfterLifetime();
    void accessTokenReportsExpiredAuthorizationOnInvalidGrant();
    void accessTokenSkipsRequestForRejectedRefreshToken();
    void invalidGrantDoesNotMarkRefreshTokenSavedDuringRenewal();
    void accessTokenReportsSaveFailureAndSavesKeptRefreshTokenOnNextCall();
    void accessTokenFailsWhenResponseHasNoRefreshTokenAndKeepsStoredValue();
    void accessTokenLogsAndRenewsAgainWhenIssuedAtIsMissing();
    void accessTokenSavesRenewalWhenCanceledAfterSending();
    void accessTokenKeepsRefreshTokenSavedDuringRenewal();
    void renewAccessTokenRenewsRejectedToken();
    void renewAccessTokenUsesTokenAlreadyRenewedByOtherCall();
    void renewAccessTokenReportsFailureKind_data();
    void renewAccessTokenReportsFailureKind();

private:
    static void saveKeys(const SageMallSettingsRepository& settingsRepository,
                         const QMap<QString, QString>& credentials);

private:
    QTemporaryDir m_temporaryDirectory{};
    QString m_settingsPath{};
};

void SageCafe24AccessTokenSourceTest::init()
{
    QVERIFY(m_temporaryDirectory.isValid());
    m_settingsPath = m_temporaryDirectory.filePath(
        QStringLiteral("%1-%2.ini")
            .arg(QString::fromLatin1(QTest::currentTestFunction()), QString::fromLatin1(QTest::currentDataTag())));
}

void SageCafe24AccessTokenSourceTest::cleanup()
{
    if (QFile::exists(m_settingsPath)) {
        QVERIFY(
            QFile::setPermissions(m_settingsPath, QFile::permissions(m_settingsPath) | SAGE_TEST_WRITE_PERMISSIONS));
    }
}

void SageCafe24AccessTokenSourceTest::saveKeys(const SageMallSettingsRepository& settingsRepository,
                                               const QMap<QString, QString>& credentials)
{
    SageMallFetchErrorDto error;
    QVERIFY2(settingsRepository.saveCredentials(SageMall::Cafe24, credentials, error), qPrintable(error.m_cause));
}

void SageCafe24AccessTokenSourceTest::accessTokenReuseMsIsLifetimeLessOneMinute_data()
{
    QTest::addColumn<QByteArray>("tokenBody");
    QTest::addColumn<qint64>("reuseMs");

    QTest::newRow("docs example without zone")
        << QByteArray("{\"access_token\":\"access-1\",\"expires_at\":\"2018-01-08T19:15:21.981\","
                      "\"issued_at\":\"2018-01-08T17:15:22.083\"}")
        << static_cast<qint64>(7139898);
    QTest::newRow("utc") << QByteArray("{\"expires_at\":\"2026-11-12T05:00:00.000Z\","
                                       "\"issued_at\":\"2026-11-12T03:00:00.000Z\"}")
                         << static_cast<qint64>(7140000);
    QTest::newRow("kst offset") << QByteArray("{\"expires_at\":\"2026-11-12T14:00:00.000+09:00\","
                                              "\"issued_at\":\"2026-11-12T12:00:00.000+09:00\"}")
                                << static_cast<qint64>(7140000);
}

void SageCafe24AccessTokenSourceTest::accessTokenReuseMsIsLifetimeLessOneMinute()
{
    QFETCH(QByteArray, tokenBody);
    QFETCH(qint64, reuseMs);

    const std::optional<qint64> actualReuseMs = SageCafe24AccessTokenSource::accessTokenReuseMs(tokenBody);

    QVERIFY(actualReuseMs.has_value());
    QCOMPARE(actualReuseMs.value(), reuseMs);
}

void SageCafe24AccessTokenSourceTest::accessTokenReuseMsIsEmptyWhenTimesCannotBeUsed_data()
{
    QTest::addColumn<QByteArray>("tokenBody");

    QTest::newRow("no issued_at") << QByteArray("{\"expires_at\":\"2018-01-08T19:15:21.981\"}");
    QTest::newRow("no expires_at") << QByteArray("{\"issued_at\":\"2018-01-08T17:15:22.083\"}");
    QTest::newRow("number") << QByteArray("{\"expires_at\":7200,\"issued_at\":\"2018-01-08T17:15:22.083\"}");
    QTest::newRow("unreadable") << QByteArray("{\"expires_at\":\"later\",\"issued_at\":\"2018-01-08T17:15:22.083\"}");
    QTest::newRow("one with zone") << QByteArray("{\"expires_at\":\"2018-01-08T19:15:21.981Z\","
                                                 "\"issued_at\":\"2018-01-08T17:15:22.083\"}");
    QTest::newRow("one minute") << QByteArray("{\"expires_at\":\"2018-01-08T17:16:22.083\","
                                              "\"issued_at\":\"2018-01-08T17:15:22.083\"}");
    QTest::newRow("expires before issued") << QByteArray("{\"expires_at\":\"2018-01-08T15:15:22.083\","
                                                         "\"issued_at\":\"2018-01-08T17:15:22.083\"}");
    QTest::newRow("not json") << QByteArray("expires_at=2018-01-08T19:15:21.981");
}

void SageCafe24AccessTokenSourceTest::accessTokenReuseMsIsEmptyWhenTimesCannotBeUsed()
{
    QFETCH(QByteArray, tokenBody);

    QVERIFY(!SageCafe24AccessTokenSource::accessTokenReuseMs(tokenBody).has_value());
}

void SageCafe24AccessTokenSourceTest::isInvalidGrantReadsErrorOfBadRequest_data()
{
    QTest::addColumn<int>("status");
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<bool>("isInvalidGrant");

    QTest::newRow("invalid_grant")
        << 400 << QByteArray("{\"error\":\"invalid_grant\",\"error_description\":\"Validation error: refresh_token\"}")
        << true;
    QTest::newRow("invalid_request") << 400 << QByteArray("{\"error\":\"invalid_request\"}") << false;
    QTest::newRow("unsupported_grant_type") << 400 << QByteArray("{\"error\":\"unsupported_grant_type\"}") << false;
    QTest::newRow("invalid_client") << 401 << QByteArray("{\"error\":\"invalid_client\"}") << false;
    QTest::newRow("success status") << 200 << QByteArray("{\"error\":\"invalid_grant\"}") << false;
    QTest::newRow("not json") << 400 << QByteArray("invalid_grant") << false;
}

void SageCafe24AccessTokenSourceTest::isInvalidGrantReadsErrorOfBadRequest()
{
    QFETCH(int, status);
    QFETCH(QByteArray, body);
    QFETCH(bool, isInvalidGrant);
    SageMallHttpReply reply;
    reply.m_status = status;
    reply.m_body = body;

    QCOMPARE(SageCafe24AccessTokenSource::isInvalidGrant(reply), isInvalidGrant);
}

void SageCafe24AccessTokenSourceTest::accessTokenFailsWithoutKeys()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    saveKeys(settingsRepository, {{QStringLiteral("mall_id"), QStringLiteral("myshop")},
                                  {QStringLiteral("refresh_token"), QStringLiteral("refresh-1")}});
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    int builtUrlCount = 0;
    const SageCafe24AccessTokenSource source(
        [&builtUrlCount](const QString&, const QString&, QUrl& outUrl, QString&) {
            ++builtUrlCount;
            outUrl = QUrl(SAGE_TEST_UNUSED_HOST + QStringLiteral("/api/v2/oauth/token"));
            return true;
        },
        limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;

    QVERIFY(!source.accessToken([]() { return false; }, accessToken, error));

    QCOMPARE(error.m_cause, QStringLiteral("연동 정보가 없는 쇼핑몰입니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Mall=cafe24"));
    QCOMPARE(builtUrlCount, 0);
    QVERIFY(accessToken.m_value.isEmpty());
}

void SageCafe24AccessTokenSourceTest::accessTokenFailsWithoutRefreshToken()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    saveKeys(settingsRepository, {{QStringLiteral("mall_id"), QStringLiteral("myshop")},
                                  {QStringLiteral("client_id"), QStringLiteral("client-1")},
                                  {QStringLiteral("client_secret"), QStringLiteral("secret-1")}});
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    int builtUrlCount = 0;
    const SageCafe24AccessTokenSource source(
        [&builtUrlCount](const QString&, const QString&, QUrl& outUrl, QString&) {
            ++builtUrlCount;
            outUrl = QUrl(SAGE_TEST_UNUSED_HOST + QStringLiteral("/api/v2/oauth/token"));
            return true;
        },
        limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;

    QVERIFY(!source.accessToken([]() { return false; }, accessToken, error));

    QCOMPARE(error.m_cause, QStringLiteral("연동 정보가 없는 쇼핑몰입니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Mall=cafe24"));
    QCOMPARE(builtUrlCount, 0);
}

void SageCafe24AccessTokenSourceTest::accessTokenReportsBadMallIdBeforeRequest()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    saveKeys(settingsRepository, {{QStringLiteral("mall_id"), QStringLiteral("evil.com/x")},
                                  {QStringLiteral("client_id"), QStringLiteral("client-1")},
                                  {QStringLiteral("client_secret"), QStringLiteral("secret-1")},
                                  {QStringLiteral("refresh_token"), QStringLiteral("refresh-1")}});
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageCafe24AccessTokenSource source(&SageCafe24ConnectionChecker::apiUrl, limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;

    QVERIFY(!source.accessToken([]() { return false; }, accessToken, error));

    QCOMPARE(error.m_cause, QStringLiteral("쇼핑몰 ID는 영문 · 숫자 · 하이픈(-)만 쓸 수 있습니다."));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-1"));
}

void SageCafe24AccessTokenSourceTest::accessTokenEndsWhenCanceledBeforeRequest()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    saveKeys(settingsRepository, {{QStringLiteral("mall_id"), QStringLiteral("myshop")},
                                  {QStringLiteral("client_id"), QStringLiteral("client-1")},
                                  {QStringLiteral("client_secret"), QStringLiteral("secret-1")},
                                  {QStringLiteral("refresh_token"), QStringLiteral("refresh-1")}});
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    QString builtMallId;
    QString builtPath;
    const SageCafe24AccessTokenSource source(
        [&builtMallId, &builtPath](const QString& mallId, const QString& path, QUrl& outUrl, QString&) {
            builtMallId = mallId;
            builtPath = path;
            outUrl = QUrl(SAGE_TEST_UNUSED_HOST + QStringLiteral("/api/v2/oauth/token"));
            return true;
        },
        limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;

    QVERIFY(!source.accessToken([]() { return true; }, accessToken, error));

    QCOMPARE(error.m_cause, QStringLiteral("요청이 취소되었습니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Mall=cafe24"));
    QCOMPARE(builtMallId, QStringLiteral("myshop"));
    QCOMPARE(builtPath, QStringLiteral("/api/v2/oauth/token"));
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-1"));
}

void SageCafe24AccessTokenSourceTest::accessTokenReusesRenewedTokenWithoutSecondRenewal()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {renewedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")),
                    renewedTokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3"))},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken firstAccessToken;
    SageCafe24AccessToken secondAccessToken;
    SageMallFetchErrorDto error;

    QVERIFY2(source.accessToken(notCanceled(), firstAccessToken, error), qPrintable(error.m_cause));
    QVERIFY2(source.accessToken(notCanceled(), secondAccessToken, error), qPrintable(error.m_cause));

    QCOMPARE(served.m_connectionCount, 1);
    QCOMPARE(firstAccessToken.m_value, QStringLiteral("access-1"));
    QCOMPARE(firstAccessToken.m_mallId, QStringLiteral("myshop"));
    QVERIFY(!firstAccessToken.m_isReused);
    QCOMPARE(secondAccessToken.m_value, QStringLiteral("access-1"));
    QCOMPARE(secondAccessToken.m_mallId, QStringLiteral("myshop"));
    QVERIFY(secondAccessToken.m_isReused);
}

void SageCafe24AccessTokenSourceTest::accessTokenRenewsOnceForConcurrentCalls()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {renewedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")),
                    renewedTokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3"))},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken firstAccessToken;
    SageCafe24AccessToken secondAccessToken;
    SageMallFetchErrorDto firstError;
    SageMallFetchErrorDto secondError;
    bool isFirstProvided = false;
    bool isSecondProvided = false;
    QSemaphore readyCalls;
    QSemaphore startGate;
    QAtomicInt finishedCallCount;
    const std::function<void(SageCafe24AccessToken&, SageMallFetchErrorDto&, bool&)> callAtSameStart =
        [&source, &readyCalls, &startGate, &finishedCallCount](SageCafe24AccessToken& outAccessToken,
                                                               SageMallFetchErrorDto& outError, bool& outIsProvided) {
            readyCalls.release();
            startGate.acquire();
            outIsProvided = source.accessToken(notCanceled(), outAccessToken, outError);
            finishedCallCount.fetchAndAddRelease(1);
        };
    QThreadPool pool;
    pool.setMaxThreadCount(SAGE_TEST_CONCURRENT_CALL_COUNT);

    pool.start([&callAtSameStart, &firstAccessToken, &firstError, &isFirstProvided]() {
        callAtSameStart(firstAccessToken, firstError, isFirstProvided);
    });
    pool.start([&callAtSameStart, &secondAccessToken, &secondError, &isSecondProvided]() {
        callAtSameStart(secondAccessToken, secondError, isSecondProvided);
    });
    const bool areCallsReady = readyCalls.tryAcquire(SAGE_TEST_CONCURRENT_CALL_COUNT, SAGE_TEST_CALLS_DONE_LIMIT_MS);
    startGate.release(SAGE_TEST_CONCURRENT_CALL_COUNT);
    QVERIFY(areCallsReady);
    QVERIFY(QTest::qWaitFor(
        [&finishedCallCount]() { return finishedCallCount.loadAcquire() == SAGE_TEST_CONCURRENT_CALL_COUNT; },
        SAGE_TEST_CALLS_DONE_LIMIT_MS));
    pool.waitForDone();

    QVERIFY2(isFirstProvided, qPrintable(firstError.m_cause));
    QVERIFY2(isSecondProvided, qPrintable(secondError.m_cause));
    QCOMPARE(served.m_connectionCount, 1);
    QCOMPARE(firstAccessToken.m_value, QStringLiteral("access-1"));
    QCOMPARE(secondAccessToken.m_value, QStringLiteral("access-1"));
    QVERIFY(firstAccessToken.m_isReused != secondAccessToken.m_isReused);
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-2"));
}

void SageCafe24AccessTokenSourceTest::accessTokenSavesRenewedRefreshTokenRightAway()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {renewedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2"))}, served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;

    QVERIFY2(source.accessToken(notCanceled(), accessToken, error), qPrintable(error.m_cause));

    QCOMPARE(served.m_requests.size(), 1);
    QVERIFY(served.m_requests.at(0).startsWith("POST /api/v2/oauth/token "));
    QVERIFY(served.m_requests.at(0).contains("Authorization: Basic Y2xpZW50LTE6c2VjcmV0LTE="));
    QVERIFY(served.m_requests.at(0).contains("Content-Type: application/x-www-form-urlencoded"));
    QVERIFY(served.m_requests.at(0).endsWith(renewalForm(QStringLiteral("refresh-1"))));
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-2"));
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token_expires_at")),
             SAGE_TEST_RENEWED_REFRESH_TOKEN_EXPIRES_AT);
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("mall_id")), QStringLiteral("myshop"));
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("client_id")), QStringLiteral("client-1"));
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("client_secret")), QStringLiteral("secret-1"));
}

void SageCafe24AccessTokenSourceTest::accessTokenRenewsWithRenewedRefreshTokenAfterLifetime()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {shortLivedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")),
                    shortLivedTokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3"))},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken firstAccessToken;
    SageCafe24AccessToken reusedAccessToken;
    SageCafe24AccessToken renewedAccessToken;
    SageMallFetchErrorDto error;

    QVERIFY2(source.accessToken(notCanceled(), firstAccessToken, error), qPrintable(error.m_cause));
    QVERIFY2(source.accessToken(notCanceled(), reusedAccessToken, error), qPrintable(error.m_cause));
    QCOMPARE(served.m_connectionCount, 1);
    QTest::qWait(SAGE_TEST_SHORT_REUSE_PASSED_WAIT_MS);
    QVERIFY2(source.accessToken(notCanceled(), renewedAccessToken, error), qPrintable(error.m_cause));

    QCOMPARE(reusedAccessToken.m_value, QStringLiteral("access-1"));
    QVERIFY(reusedAccessToken.m_isReused);
    QCOMPARE(renewedAccessToken.m_value, QStringLiteral("access-2"));
    QVERIFY(!renewedAccessToken.m_isReused);
    QCOMPARE(served.m_requests.size(), 2);
    QVERIFY(served.m_requests.at(0).endsWith(renewalForm(QStringLiteral("refresh-1"))));
    QVERIFY(served.m_requests.at(1).endsWith(renewalForm(QStringLiteral("refresh-2"))));
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-3"));
}

void SageCafe24AccessTokenSourceTest::accessTokenReportsExpiredAuthorizationOnInvalidGrant()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {httpResponse(QByteArray("400 Bad Request"),
                                 QByteArray("{\"error\":\"invalid_grant\","
                                            "\"error_description\":\"Validation error: refresh_token\"}"))},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;

    QVERIFY(!source.accessToken(notCanceled(), accessToken, error));

    QCOMPARE(error.m_cause, QStringLiteral("CAFE24 인증이 만료되었습니다. 연결 확인 창에서 다시 인증하세요."));
    QCOMPARE(error.m_serverResponse,
             QStringLiteral("{\"error\":\"invalid_grant\",\"error_description\":\"Validation error: refresh_token\"}"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
    QCOMPARE(served.m_connectionCount, 1);
    QVERIFY(accessToken.m_value.isEmpty());
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-1"));
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("rejected_refresh_token_sha256")),
             QStringLiteral("bd473e5dcdce2510c2df4f0c5a54a605fa3647fe74afae20a8cdb8b91b1a1f63"));
    QVERIFY(!settingsFileText(m_settingsPath).contains("rejected_refresh_token=refresh-1"));
}

void SageCafe24AccessTokenSourceTest::accessTokenSkipsRequestForRejectedRefreshToken()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {renewedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2"))}, served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    saveKeys(settingsRepository,
             {{QStringLiteral("rejected_refresh_token_sha256"),
               QStringLiteral("bd473e5dcdce2510c2df4f0c5a54a605fa3647fe74afae20a8cdb8b91b1a1f63")}});
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageCafe24TokenFailure failure = SageCafe24TokenFailure::None;
    SageMallFetchErrorDto error;

    QVERIFY(!source.renewAccessToken(QString(), notCanceled(), accessToken, failure, error));

    QVERIFY(failure == SageCafe24TokenFailure::AuthExpired);
    QCOMPARE(error.m_cause, QStringLiteral("CAFE24 인증이 만료되었습니다. 연결 확인 창에서 다시 인증하세요."));
    QCOMPARE(served.m_connectionCount, 0);
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-1"));
}

void SageCafe24AccessTokenSourceTest::invalidGrantDoesNotMarkRefreshTokenSavedDuringRenewal()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {httpResponse(QByteArray("400 Bad Request"), QByteArray("{\"error\":\"invalid_grant\"}"))},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;
    bool isProvided = true;
    QAtomicInt finishedCallCount;
    QThreadPool pool;
    pool.setMaxThreadCount(SAGE_TEST_SINGLE_CALL_COUNT);

    pool.start([&source, &accessToken, &error, &isProvided, &finishedCallCount]() {
        isProvided = source.accessToken(notCanceled(), accessToken, error);
        finishedCallCount.fetchAndAddRelease(1);
    });
    QVERIFY(server.waitForNewConnection(SAGE_TEST_CALLS_DONE_LIMIT_MS));
    saveKeys(settingsRepository,
             {{QStringLiteral("refresh_token"), QStringLiteral("refresh-from-check")},
              {QStringLiteral("refresh_token_expires_at"), QStringLiteral("2099-12-01T12:00:00.000")}});
    QVERIFY(QTest::qWaitFor(
        [&finishedCallCount]() { return finishedCallCount.loadAcquire() == SAGE_TEST_SINGLE_CALL_COUNT; },
        SAGE_TEST_CALLS_DONE_LIMIT_MS));
    pool.waitForDone();

    QVERIFY(!isProvided);
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-from-check"));
    QVERIFY(storedValue(settingsRepository, QStringLiteral("rejected_refresh_token_sha256")).isEmpty());
    QVERIFY(settingsRepository.savedConnection(SageMall::Cafe24, {}).m_authorizationState ==
            SageMallAuthorizationState::Valid);
}

void SageCafe24AccessTokenSourceTest::accessTokenReportsSaveFailureAndSavesKeptRefreshTokenOnNextCall()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {renewedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")),
                    renewedTokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3"))},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    QVERIFY(QFile::setPermissions(m_settingsPath, SAGE_TEST_READ_ONLY_PERMISSIONS));
    SageCafe24AccessToken failedAccessToken;
    SageMallFetchErrorDto saveError;

    QVERIFY(!source.accessToken(notCanceled(), failedAccessToken, saveError));

    QCOMPARE(saveError.m_cause, QStringLiteral("연동 정보를 저장하지 못했습니다.\n\n사유: 설정 파일 저장 실패."));
    QCOMPARE(saveError.m_detail, QStringLiteral("File=%1").arg(m_settingsPath));
    QCOMPARE(saveError.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QVERIFY(failedAccessToken.m_value.isEmpty());
    QCOMPARE(served.m_connectionCount, 1);
    QVERIFY(settingsFileText(m_settingsPath).contains("refresh_token=refresh-1"));
    SageCafe24AccessToken stillReadOnlyAccessToken;
    SageMallFetchErrorDto stillReadOnlyError;

    QVERIFY(!source.accessToken(notCanceled(), stillReadOnlyAccessToken, stillReadOnlyError));

    QCOMPARE(stillReadOnlyError.m_cause, saveError.m_cause);
    QCOMPARE(stillReadOnlyError.m_detail, saveError.m_detail);
    QVERIFY(stillReadOnlyAccessToken.m_value.isEmpty());
    QCOMPARE(served.m_connectionCount, 1);
    QVERIFY(settingsFileText(m_settingsPath).contains("refresh_token=refresh-1"));
    QVERIFY(QFile::setPermissions(m_settingsPath, QFile::permissions(m_settingsPath) | SAGE_TEST_WRITE_PERMISSIONS));
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;

    QVERIFY2(source.accessToken(notCanceled(), accessToken, error), qPrintable(error.m_cause));

    QCOMPARE(accessToken.m_value, QStringLiteral("access-1"));
    QVERIFY(accessToken.m_isReused);
    QCOMPARE(served.m_connectionCount, 1);
    QVERIFY(settingsFileText(m_settingsPath).contains("refresh_token=refresh-2"));
    QVERIFY(settingsFileText(m_settingsPath).contains("refresh_token_expires_at=2018-01-22T17:15:22.083"));
}

void SageCafe24AccessTokenSourceTest::accessTokenFailsWhenResponseHasNoRefreshTokenAndKeepsStoredValue()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {okResponse(QByteArray("{\"access_token\":\"access-1\",\"expires_at\":\"2018-01-08T19:15:21.981\","
                                          "\"issued_at\":\"2018-01-08T17:15:22.083\"}"))},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;

    QVERIFY(!source.accessToken(notCanceled(), accessToken, error));

    QCOMPARE(error.m_cause, QStringLiteral("토큰 응답에 refresh_token 값이 없습니다."));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
    QCOMPARE(served.m_connectionCount, 1);
    QVERIFY(accessToken.m_value.isEmpty());
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-1"));
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token_expires_at")),
             SAGE_TEST_STORED_REFRESH_TOKEN_EXPIRES_AT);
}

void SageCafe24AccessTokenSourceTest::accessTokenLogsAndRenewsAgainWhenIssuedAtIsMissing()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {okResponse(QByteArray("{\"access_token\":\"access-1\",\"expires_at\":\"2018-01-08T19:15:21.981\","
                                          "\"refresh_token\":\"refresh-2\"}")),
                    okResponse(QByteArray("{\"access_token\":\"access-2\",\"expires_at\":\"2018-01-08T19:15:21.981\","
                                          "\"refresh_token\":\"refresh-3\"}"))},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken firstAccessToken;
    SageCafe24AccessToken secondAccessToken;
    SageMallFetchErrorDto error;
    const QString notRememberedMessage =
        QStringLiteral("CAFE24 access token의 issued_at · expires_at를 읽지 못했거나 유효시간이 여유보다 짧아 "
                       "기억하지 않습니다. 이번 받기에만 씁니다.");
    const QRegularExpression notRememberedPattern(
        QStringLiteral("^%1$").arg(QRegularExpression::escape(notRememberedMessage)));

    QTest::ignoreMessage(QtWarningMsg, notRememberedPattern);
    QVERIFY2(source.accessToken(notCanceled(), firstAccessToken, error), qPrintable(error.m_cause));
    QTest::ignoreMessage(QtWarningMsg, notRememberedPattern);
    QVERIFY2(source.accessToken(notCanceled(), secondAccessToken, error), qPrintable(error.m_cause));

    QCOMPARE(firstAccessToken.m_value, QStringLiteral("access-1"));
    QCOMPARE(secondAccessToken.m_value, QStringLiteral("access-2"));
    QCOMPARE(served.m_connectionCount, 2);
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-3"));
}

void SageCafe24AccessTokenSourceTest::accessTokenSavesRenewalWhenCanceledAfterSending()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {renewedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2"))}, served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;
    bool isProvided = false;
    QAtomicInt isCancelRequested;
    QAtomicInt finishedCallCount;
    QThreadPool pool;
    pool.setMaxThreadCount(SAGE_TEST_SINGLE_CALL_COUNT);

    pool.start([&source, &accessToken, &error, &isProvided, &isCancelRequested, &finishedCallCount]() {
        isProvided = source.accessToken([&isCancelRequested]() { return isCancelRequested.loadAcquire() != 0; },
                                        accessToken, error);
        finishedCallCount.fetchAndAddRelease(1);
    });
    QVERIFY(server.waitForNewConnection(SAGE_TEST_CALLS_DONE_LIMIT_MS));
    isCancelRequested.storeRelease(1);
    QTest::qSleep(SAGE_TEST_CANCEL_SEEN_WAIT_MS);
    QVERIFY(QTest::qWaitFor(
        [&finishedCallCount]() { return finishedCallCount.loadAcquire() == SAGE_TEST_SINGLE_CALL_COUNT; },
        SAGE_TEST_CALLS_DONE_LIMIT_MS));
    pool.waitForDone();

    QVERIFY2(isProvided, qPrintable(error.m_cause));
    QCOMPARE(accessToken.m_value, QStringLiteral("access-1"));
    QCOMPARE(served.m_connectionCount, 1);
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-2"));
}

void SageCafe24AccessTokenSourceTest::accessTokenKeepsRefreshTokenSavedDuringRenewal()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {renewedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2"))}, served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto error;
    bool isProvided = false;
    QAtomicInt finishedCallCount;
    QThreadPool pool;
    pool.setMaxThreadCount(SAGE_TEST_SINGLE_CALL_COUNT);

    pool.start([&source, &accessToken, &error, &isProvided, &finishedCallCount]() {
        isProvided = source.accessToken(notCanceled(), accessToken, error);
        finishedCallCount.fetchAndAddRelease(1);
    });
    QVERIFY(server.waitForNewConnection(SAGE_TEST_CALLS_DONE_LIMIT_MS));
    saveKeys(settingsRepository, {{QStringLiteral("refresh_token"), QStringLiteral("refresh-from-check")}});
    QVERIFY(QTest::qWaitFor(
        [&finishedCallCount]() { return finishedCallCount.loadAcquire() == SAGE_TEST_SINGLE_CALL_COUNT; },
        SAGE_TEST_CALLS_DONE_LIMIT_MS));
    pool.waitForDone();

    QVERIFY2(isProvided, qPrintable(error.m_cause));
    QCOMPARE(accessToken.m_value, QStringLiteral("access-1"));
    QCOMPARE(served.m_connectionCount, 1);
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-from-check"));

    SageCafe24AccessToken reusedAccessToken;
    QVERIFY2(source.accessToken(notCanceled(), reusedAccessToken, error), qPrintable(error.m_cause));

    QCOMPARE(reusedAccessToken.m_value, QStringLiteral("access-1"));
    QVERIFY(reusedAccessToken.m_isReused);
    QCOMPARE(served.m_connectionCount, 1);
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-from-check"));
}

void SageCafe24AccessTokenSourceTest::renewAccessTokenRenewsRejectedToken()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {renewedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")),
                    renewedTokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3"))},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken rejectedAccessToken;
    SageCafe24AccessToken renewedAccessToken;
    SageCafe24TokenFailure failure = SageCafe24TokenFailure::Other;
    SageMallFetchErrorDto error;
    QVERIFY2(source.accessToken(notCanceled(), rejectedAccessToken, error), qPrintable(error.m_cause));

    QVERIFY2(source.renewAccessToken(rejectedAccessToken.m_value, notCanceled(), renewedAccessToken, failure, error),
             qPrintable(error.m_cause));

    QCOMPARE(failure, SageCafe24TokenFailure::None);
    QCOMPARE(renewedAccessToken.m_value, QStringLiteral("access-2"));
    QVERIFY(!renewedAccessToken.m_isReused);
    QCOMPARE(served.m_requests.size(), 2);
    QVERIFY(served.m_requests.at(1).endsWith(renewalForm(QStringLiteral("refresh-2"))));
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-3"));
}

void SageCafe24AccessTokenSourceTest::renewAccessTokenUsesTokenAlreadyRenewedByOtherCall()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {renewedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")),
                    renewedTokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3")),
                    renewedTokenResponse(QStringLiteral("access-3"), QStringLiteral("refresh-4"))},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken rejectedAccessToken;
    SageCafe24AccessToken renewedByOtherCall;
    SageCafe24AccessToken accessToken;
    SageCafe24TokenFailure failure = SageCafe24TokenFailure::Other;
    SageMallFetchErrorDto error;
    QVERIFY2(source.accessToken(notCanceled(), rejectedAccessToken, error), qPrintable(error.m_cause));
    QVERIFY2(source.renewAccessToken(rejectedAccessToken.m_value, notCanceled(), renewedByOtherCall, failure, error),
             qPrintable(error.m_cause));

    QVERIFY2(source.renewAccessToken(rejectedAccessToken.m_value, notCanceled(), accessToken, failure, error),
             qPrintable(error.m_cause));

    QCOMPARE(failure, SageCafe24TokenFailure::None);
    QCOMPARE(renewedByOtherCall.m_value, QStringLiteral("access-2"));
    QCOMPARE(accessToken.m_value, QStringLiteral("access-2"));
    QVERIFY(accessToken.m_isReused);
    QCOMPARE(served.m_connectionCount, 2);
    QCOMPARE(storedValue(settingsRepository, QStringLiteral("refresh_token")), QStringLiteral("refresh-3"));
}

void SageCafe24AccessTokenSourceTest::renewAccessTokenReportsFailureKind_data()
{
    QTest::addColumn<QByteArray>("renewalResponse");
    QTest::addColumn<bool>("isSettingsReadOnly");
    QTest::addColumn<SageCafe24TokenFailure>("expectedFailure");
    QTest::addColumn<QString>("expectedErrorStart");
    QTest::addColumn<QString>("expectedServerResponse");

    QTest::newRow("invalid_grant") << httpResponse(QByteArray("400 Bad Request"),
                                                   QByteArray("{\"error\":\"invalid_grant\"}"))
                                   << false << SageCafe24TokenFailure::AuthExpired
                                   << QStringLiteral("CAFE24 인증이 만료되었습니다.")
                                   << QStringLiteral("{\"error\":\"invalid_grant\"}");
    QTest::newRow("refresh token not saved")
        << renewedTokenResponse(QStringLiteral("access-2"), QStringLiteral("refresh-3")) << true
        << SageCafe24TokenFailure::CredentialsSaveFailed << QStringLiteral("연동 정보를 저장하지 못했습니다.")
        << QString();
    QTest::newRow("no refresh token")
        << okResponse(QByteArray("{\"access_token\":\"access-2\",\"expires_at\":\"2018-01-08T19:15:21.981\","
                                 "\"issued_at\":\"2018-01-08T17:15:22.083\"}"))
        << false << SageCafe24TokenFailure::CredentialsSaveFailed
        << QStringLiteral("토큰 응답에 refresh_token 값이 없습니다.")
        << QStringLiteral("{\"access_token\":\"****\",\"expires_at\":\"2018-01-08T19:15:21.981\","
                          "\"issued_at\":\"2018-01-08T17:15:22.083\"}");
    QTest::newRow("refresh token not saved without access token")
        << okResponse(QByteArray("{\"expires_at\":\"2018-01-08T19:15:21.981\",\"refresh_token\":\"refresh-3\","
                                 "\"issued_at\":\"2018-01-08T17:15:22.083\"}"))
        << true << SageCafe24TokenFailure::CredentialsSaveFailed << QStringLiteral("연동 정보를 저장하지 못했습니다.")
        << QString();
    QTest::newRow("no access token")
        << okResponse(QByteArray("{\"expires_at\":\"2018-01-08T19:15:21.981\",\"refresh_token\":\"refresh-3\","
                                 "\"issued_at\":\"2018-01-08T17:15:22.083\"}"))
        << false << SageCafe24TokenFailure::Other << QStringLiteral("토큰 응답에 access_token 값이 없습니다.")
        << QStringLiteral("{\"expires_at\":\"2018-01-08T19:15:21.981\",\"refresh_token\":\"****\","
                          "\"issued_at\":\"2018-01-08T17:15:22.083\"}");
    QTest::newRow("server error") << httpResponse(QByteArray("500 Internal Server Error"), QByteArray("oops")) << false
                                  << SageCafe24TokenFailure::Other << QStringLiteral("연결 실패 (HTTP 500)")
                                  << QStringLiteral("oops");
}

void SageCafe24AccessTokenSourceTest::renewAccessTokenReportsFailureKind()
{
    QFETCH(QByteArray, renewalResponse);
    QFETCH(bool, isSettingsReadOnly);
    QFETCH(SageCafe24TokenFailure, expectedFailure);
    QFETCH(QString, expectedErrorStart);
    QFETCH(QString, expectedServerResponse);
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server,
                   {renewedTokenResponse(QStringLiteral("access-1"), QStringLiteral("refresh-2")), renewalResponse},
                   served);
    const SageMallSettingsRepository settingsRepository(m_settingsPath);
    saveKeys(settingsRepository, linkedCredentials());
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCafe24AccessTokenSource source(localApiUrl(server), limiter, settingsRepository);
    SageCafe24AccessToken rejectedAccessToken;
    SageMallFetchErrorDto error;
    QVERIFY2(source.accessToken(notCanceled(), rejectedAccessToken, error), qPrintable(error.m_cause));
    if (isSettingsReadOnly) {
        QVERIFY(QFile::setPermissions(m_settingsPath, SAGE_TEST_READ_ONLY_PERMISSIONS));
    }
    SageCafe24AccessToken renewedAccessToken;
    SageCafe24TokenFailure failure = SageCafe24TokenFailure::None;

    QVERIFY(!source.renewAccessToken(rejectedAccessToken.m_value, notCanceled(), renewedAccessToken, failure, error));

    QCOMPARE(failure, expectedFailure);
    QVERIFY2(error.m_cause.startsWith(expectedErrorStart), qPrintable(error.m_cause));
    QCOMPARE(error.m_serverResponse, expectedServerResponse);
    QCOMPARE(served.m_connectionCount, 2);
}

QTEST_GUILESS_MAIN(SageCafe24AccessTokenSourceTest)
#include "SageCafe24AccessTokenSourceTest.moc"
