#include "infra/mall/SageMallHttp.h"

#include "SageTestMallServer.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QAtomicInt>
#include <QByteArray>
#include <QChar>
#include <QDeadlineTimer>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QLatin1Char>
#include <QList>
#include <QMap>
#include <QNetworkRequest>
#include <QObject>
#include <QString>
#include <QTcpServer>
#include <QTest>
#include <QThreadPool>
#include <QUrl>
#include <QtTypes>

#include <optional>
#include <utility>

using SageTestMallServer::SageTestServedRequests;
using SageTestMallServer::serveResponses;

namespace {

constexpr int SAGE_TEST_CANCEL_AFTER_MS = SAGE_MALL_CANCEL_POLL_MS * 2;
constexpr qint64 SAGE_TEST_CANCELED_REQUEST_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 40;
constexpr int SAGE_TEST_NO_CONNECTION_WAIT_MS = SAGE_MALL_CANCEL_POLL_MS * 4;
constexpr qint64 SAGE_TEST_CANCELED_WAIT_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 6;
constexpr qint64 SAGE_TEST_RETRY_AFTER_ONE_SECOND_MS = 1000;
constexpr int SAGE_TEST_REQUEST_INTERVAL_MS = 2000;
constexpr qint64 SAGE_TEST_NO_WAIT = -1;
constexpr int SAGE_TEST_OTHER_REQUEST_DELAY_MS = 200;
constexpr int SAGE_TEST_GETS_DONE_LIMIT_MS = 10000;
constexpr int SAGE_TEST_CONCURRENT_GET_COUNT = 2;
constexpr int SAGE_TEST_HELD_TURN_CHECK_MS = 300;
constexpr qint64 SAGE_TEST_HELD_GET_LIMIT_MS = 1000;
constexpr int SAGE_TEST_ALLOWED_ERRORS = 20;
constexpr int SAGE_TEST_NO_ALLOWED_ERRORS = 0;
constexpr int SAGE_TEST_ONE_ALLOWED_ERROR = 1;
constexpr int SAGE_TEST_LONG_ERROR_WINDOW_MS = 60000;
constexpr int SAGE_TEST_ERROR_HOLD_MS = 600000;

const QByteArray SAGE_TEST_RATE_LIMITED_RETRY_AFTER_ONE =
    QByteArray("HTTP/1.1 429 Too Many Requests\r\nRetry-After: 1\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
const QByteArray SAGE_TEST_RATE_LIMITED_RETRY_AFTER_TEN =
    QByteArray("HTTP/1.1 429 Too Many Requests\r\nRetry-After: 10\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
const QByteArray SAGE_TEST_RATE_LIMITED_RETRY_AFTER_SIXTEEN =
    QByteArray("HTTP/1.1 429 Too Many Requests\r\nRetry-After: 16\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
const QByteArray SAGE_TEST_RATE_LIMITED_WITHOUT_WAIT =
    QByteArray("HTTP/1.1 429 Too Many Requests\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
const QByteArray SAGE_TEST_SERVER_ERROR =
    QByteArray("HTTP/1.1 500 Internal Server Error\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
const QByteArray SAGE_TEST_BAD_REQUEST =
    QByteArray("HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
const QByteArray SAGE_TEST_TRUNCATED_OK =
    QByteArray("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: "
               "100\r\nConnection: close\r\n\r\n{\"ok\":");
const QByteArray SAGE_TEST_OK = QByteArray("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: "
                                           "11\r\nConnection: close\r\n\r\n{\"ok\":true}");

QNetworkRequest localPortRequest(quint16 port)
{
    return QNetworkRequest(QUrl(QStringLiteral("http://127.0.0.1:%1/").arg(port)));
}

QNetworkRequest localServerRequest(const QTcpServer& server)
{
    return localPortRequest(server.serverPort());
}

QMap<SageMall, SageMallErrorHoldRule> coupangHoldOnFirstErrorRules()
{
    return {
        {SageMall::Coupang, {SAGE_TEST_NO_ALLOWED_ERRORS, SAGE_TEST_LONG_ERROR_WINDOW_MS, SAGE_TEST_ERROR_HOLD_MS}}};
}

}

class SageMallHttpTest : public QObject
{
    Q_OBJECT

private slots:
    void failureMessageExplainsStatus_data();
    void failureMessageExplainsStatus();
    void failureMessageFindsIpBeyondPreview();
    void failureMessageShowsBodyPreviewOnly();
    void failureMessageShowsHeldTimeRoundedUpWithoutBody();
    void tokenFailureMessageKeepsBadKeyReasonForBadRequest_data();
    void tokenFailureMessageKeepsBadKeyReasonForBadRequest();
    void failureMessageShowsTimeoutSeconds();
    void failureErrorSplitsCauseAndServerResponse_data();
    void failureErrorSplitsCauseAndServerResponse();
    void failureErrorKeepsServerResponseEmptyWithoutServerReply_data();
    void failureErrorKeepsServerResponseEmptyWithoutServerReply();
    void tokenFailureErrorKeepsBadKeyCauseForBadRequest();
    void detailMessageJoinsDetailAndAddsServerResponseOnlyWhenPresent();
    void isTransientFailureCoversServerErrorAndNetworkError_data();
    void isTransientFailureCoversServerErrorAndNetworkError();
    void readAccessTokenReadsTokenField();
    void readAccessTokenFailsWithoutToken();
    void responseErrorKeepsRawBodyOrMarksEmptyBodyMissing();
    void resolveResponseValueErrorKeepsShortBodyAndMeasuresLongBody_data();
    void resolveResponseValueErrorKeepsShortBodyAndMeasuresLongBody();
    void resolveResponseValueErrorLeavesOtherStates();
    void readAccessTokenMasksSecretsInServerResponse();
    void maskedSecretsHidesSecretValues_data();
    void maskedSecretsHidesSecretValues();
    void maskedSecretsKeepsTextWithoutSecrets();
    void failureErrorMasksSecretsInServerResponse();
    void serverResponsePreviewMasksBeforeCuttingToPreview();
    void formBodyPercentEncodesKeysAndValues();
    void rateLimitHeadersKeepOnlyLimitHeadersInDefinedOrder();
    void rateLimitHeadersKeepCafe24AnalyticsTokenBucketHeaders();
    void retryDecisionFollowsRateLimitRule_data();
    void retryDecisionFollowsRateLimitRule();
    void retryDecisionWaitsLongerOfBothHeaders();
    void retryDecisionWaitsTimeRemainWhenCallRemainIsZero();
    void retryWaitHeadersAreKeptAsRateLimitHeaders();
    void getRetriesOnceAfterRetryAfterAndSucceeds();
    void getFailsWhenRetryIsAlsoRateLimited();
    void getDoesNotRetryWithoutWaitHeader();
    void getEndsSoonWhenCanceledDuringRetryWait();
    void getRetryWaitsRequestIntervalAgain();
    void rateLimitedReplyHoldsOtherRequestOfSameMall();
    void getHoldsMallWithoutRetryWhenWaitIsOverLimit();
    void getHoldsMallAgainWhenRetryIsAlsoRateLimited();
    void getWithoutWaitHeaderDoesNotHoldMall();
    void getOfMallHeldOverLimitFailsAtOnceWithoutSending();
    void coupangErrorsOverAllowedCountFailNextGetAtOnceWithoutSending();
    void canceledCoupangGetIsNotCountedAsError();
    void coupangNetworkErrorIsCountedAsError();
    void coupangSuccessIsNotCountedAsError();
    void postFormRetriesOnceWithNewBodyAndSucceeds();
    void getRetriesOnceAfterServerErrorAndSucceeds();
    void getFailsWhenServerErrorRetryAlsoFails();
    void getReturnsFirstServerErrorWhenRetryTurnIsHeld();
    void getDoesNotSendThirdRequestWhenRateLimitRetryGetsServerError();
    void serverErrorRetryIsCountedAsAnotherError();
    void getDoesNotRetryClientError();
    void postFormDoesNotRetryServerError();
    void getRetriesCutBodyOfOkReply();
    void getReportsCutBodyAsNetworkErrorWhenRetryIsAlsoCut();
    void postFormReportsTransferTimeout();
    void getEndsSoonAfterCancelWhileServerDoesNotRespond();
    void alreadyCanceledPostEndsWithoutConnecting();
    void waitForIntervalEndsSoonAfterCancel();
    void waitForIntervalWaitsWholeIntervalWithoutCancel();
};

void SageMallHttpTest::failureMessageExplainsStatus_data()
{
    QTest::addColumn<int>("status");
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("expectedStart");

    QTest::newRow("network") << 0 << QByteArray() << QStringLiteral("네트워크 오류: host not found");
    QTest::newRow("400") << 400 << QByteArray("{}")
                         << QStringLiteral("요청을 서버가 거부했습니다 (HTTP 400)\n\n서버 응답: {}");
    QTest::newRow("401") << 401 << QByteArray("{}") << QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.");
    QTest::newRow("403 with IP") << 403 << QByteArray("{\"code\":\"GW.IP_NOT_ALLOWED\"}")
                                 << QStringLiteral("이 PC의 IP가 등록되지 않았습니다.");
    QTest::newRow("403 with korean IP") << 403 << QByteArray("허용되지 않은 IP입니다")
                                        << QStringLiteral("이 PC의 IP가 등록되지 않았습니다.");
    QTest::newRow("403 without IP") << 403 << QByteArray("{\"message\":\"SHIPPING scope denied\"}")
                                    << QStringLiteral("권한이 없습니다. API 사용 권한을 확인하세요.");
    QTest::newRow("500") << 500 << QByteArray("oops") << QStringLiteral("연결 실패 (HTTP 500)");
}

void SageMallHttpTest::failureMessageExplainsStatus()
{
    QFETCH(int, status);
    QFETCH(QByteArray, body);
    QFETCH(QString, expectedStart);
    SageMallHttpReply reply;
    reply.m_status = status;
    reply.m_body = body;
    reply.m_networkError = QStringLiteral("host not found");

    QVERIFY2(SageMallHttp::failureMessage(reply).startsWith(expectedStart),
             qPrintable(SageMallHttp::failureMessage(reply)));
}

void SageMallHttpTest::failureMessageFindsIpBeyondPreview()
{
    SageMallHttpReply reply;
    reply.m_status = 403;
    reply.m_body = QByteArray(400, 'x') + " client IP is not registered";

    QVERIFY(SageMallHttp::failureMessage(reply).startsWith(QStringLiteral("이 PC의 IP가 등록되지 않았습니다.")));
}

void SageMallHttpTest::failureMessageShowsBodyPreviewOnly()
{
    SageMallHttpReply reply;
    reply.m_status = 500;
    reply.m_body = QByteArray(300, 'a') + QByteArray(10, 'b');

    const QString message = SageMallHttp::failureMessage(reply);

    QVERIFY(message.endsWith(QString(300, QLatin1Char('a'))));
    QVERIFY(!message.contains(QLatin1Char('b')));
}

void SageMallHttpTest::failureMessageShowsHeldTimeRoundedUpWithoutBody()
{
    SageMallHttpReply reply;
    reply.m_rateLimitHoldRemainingMs = 15001;
    reply.m_body = QByteArray("{\"message\":\"too many\"}");

    QCOMPARE(SageMallHttp::failureMessage(reply), QStringLiteral("요청 제한으로 16초 뒤에 다시 요청할 수 있습니다."));
}

void SageMallHttpTest::tokenFailureMessageKeepsBadKeyReasonForBadRequest_data()
{
    QTest::addColumn<int>("status");
    QTest::addColumn<QString>("expectedMessage");

    QTest::newRow("400") << 400 << QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.\n\n서버 응답: {}");
    QTest::newRow("401") << 401 << QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.\n\n서버 응답: {}");
    QTest::newRow("500") << 500 << QStringLiteral("연결 실패 (HTTP 500)\n\n서버 응답: {}");
}

void SageMallHttpTest::tokenFailureMessageKeepsBadKeyReasonForBadRequest()
{
    QFETCH(int, status);
    QFETCH(QString, expectedMessage);
    SageMallHttpReply reply;
    reply.m_status = status;
    reply.m_body = QByteArray("{}");

    QCOMPARE(SageMallHttp::tokenFailureMessage(reply), expectedMessage);
}

void SageMallHttpTest::failureMessageShowsTimeoutSeconds()
{
    SageMallHttpReply reply;
    reply.m_isTimedOut = true;
    reply.m_networkError = QStringLiteral("Operation canceled");

    QCOMPARE(SageMallHttp::failureMessage(reply), QStringLiteral("응답 시간 초과 (15초)"));
    QCOMPARE(SageMallHttp::tokenFailureMessage(reply), QStringLiteral("응답 시간 초과 (15초)"));
}

void SageMallHttpTest::failureErrorSplitsCauseAndServerResponse_data()
{
    QTest::addColumn<int>("status");
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("expectedCause");
    QTest::addColumn<QString>("expectedServerResponse");
    QTest::addColumn<QString>("expectedDetailMessage");

    QTest::newRow("401") << 401 << QByteArray("{\"code\": 401, \"message\": \"Unauthorized\"}")
                         << QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.")
                         << QStringLiteral("{\"code\": 401, \"message\": \"Unauthorized\"}")
                         << QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.\n\n"
                                           "서버 응답: {\"code\": 401, \"message\": \"Unauthorized\"}");
    QTest::newRow("400") << 400 << QByteArray("{\"message\":\"bad · range\"}")
                         << QStringLiteral("요청을 서버가 거부했습니다 (HTTP 400)")
                         << QStringLiteral("{\"message\":\"bad · range\"}")
                         << QStringLiteral("요청을 서버가 거부했습니다 (HTTP 400)\n\n"
                                           "서버 응답: {\"message\":\"bad · range\"}");
    QTest::newRow("403 with IP")
        << 403 << QByteArray("{\"code\":\"GW.IP_NOT_ALLOWED\"}")
        << QStringLiteral("이 PC의 IP가 등록되지 않았습니다. 판매자 센터의 API 설정에 IP를 등록하세요.")
        << QStringLiteral("{\"code\":\"GW.IP_NOT_ALLOWED\"}")
        << QStringLiteral("이 PC의 IP가 등록되지 않았습니다. 판매자 센터의 API 설정에 IP를 등록하세요.\n\n"
                          "서버 응답: {\"code\":\"GW.IP_NOT_ALLOWED\"}");
    QTest::newRow("403 without IP") << 403 << QByteArray("{\"message\":\"SHIPPING scope denied\"}")
                                    << QStringLiteral("권한이 없습니다. API 사용 권한을 확인하세요.")
                                    << QStringLiteral("{\"message\":\"SHIPPING scope denied\"}")
                                    << QStringLiteral("권한이 없습니다. API 사용 권한을 확인하세요.\n\n"
                                                      "서버 응답: {\"message\":\"SHIPPING scope denied\"}");
    QTest::newRow("500") << 500 << QByteArray("oops\nline 2") << QStringLiteral("연결 실패 (HTTP 500)")
                         << QStringLiteral("oops\nline 2")
                         << QStringLiteral("연결 실패 (HTTP 500)\n\n서버 응답: oops\nline 2");
    QTest::newRow("500 empty body") << 500 << QByteArray() << QStringLiteral("연결 실패 (HTTP 500)") << QString()
                                    << QStringLiteral("연결 실패 (HTTP 500)");
    QTest::newRow("503 long body") << 503 << QByteArray(300, 'a') + QByteArray(10, 'b')
                                   << QStringLiteral("연결 실패 (HTTP 503)") << QString(300, QLatin1Char('a'))
                                   << QStringLiteral("연결 실패 (HTTP 503)\n\n서버 응답: ") +
                                          QString(300, QLatin1Char('a'));
}

void SageMallHttpTest::failureErrorSplitsCauseAndServerResponse()
{
    QFETCH(int, status);
    QFETCH(QByteArray, body);
    QFETCH(QString, expectedCause);
    QFETCH(QString, expectedServerResponse);
    QFETCH(QString, expectedDetailMessage);
    SageMallHttpReply reply;
    reply.m_status = status;
    reply.m_body = body;

    const SageMallFetchErrorDto error = SageMallHttp::failureError(reply);

    QCOMPARE(error.m_kind, SageMallErrorKind::Connection);
    QCOMPARE(error.m_cause, expectedCause);
    QCOMPARE(error.m_serverResponse, expectedServerResponse);
    QCOMPARE(error.m_serverResponseState, expectedServerResponse.isEmpty() ? SageMallServerResponseState::Missing
                                                                           : SageMallServerResponseState::Raw);
    QVERIFY(!error.m_serverResponseBytes.has_value());
    QCOMPARE(SageMallHttp::detailMessage(error), expectedDetailMessage);
    QCOMPARE(SageMallHttp::failureMessage(reply), expectedDetailMessage);
}

void SageMallHttpTest::failureErrorKeepsServerResponseEmptyWithoutServerReply_data()
{
    QTest::addColumn<bool>("isTimedOut");
    QTest::addColumn<bool>("isHeld");
    QTest::addColumn<QString>("expectedCause");

    QTest::newRow("network") << false << false << QStringLiteral("네트워크 오류: host not found");
    QTest::newRow("timeout") << true << false << QStringLiteral("응답 시간 초과 (15초)");
    QTest::newRow("held") << false << true << QStringLiteral("요청 제한으로 16초 뒤에 다시 요청할 수 있습니다.");
}

void SageMallHttpTest::failureErrorKeepsServerResponseEmptyWithoutServerReply()
{
    QFETCH(bool, isTimedOut);
    QFETCH(bool, isHeld);
    QFETCH(QString, expectedCause);
    SageMallHttpReply reply;
    reply.m_isTimedOut = isTimedOut;
    reply.m_body = QByteArray("{\"message\":\"too many\"}");
    reply.m_networkError = QStringLiteral("host not found");
    if (isHeld) {
        reply.m_rateLimitHoldRemainingMs = 15001;
    }

    const SageMallFetchErrorDto error = SageMallHttp::failureError(reply);

    QCOMPARE(error.m_cause, expectedCause);
    QVERIFY(error.m_serverResponse.isEmpty());
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Missing);
    QCOMPARE(SageMallHttp::failureMessage(reply), expectedCause);
}

void SageMallHttpTest::tokenFailureErrorKeepsBadKeyCauseForBadRequest()
{
    SageMallHttpReply reply;
    reply.m_status = 400;
    reply.m_body = QByteArray("{\"error\":\"invalid_client\"}");

    const SageMallFetchErrorDto error = SageMallHttp::tokenFailureError(reply);

    QCOMPARE(error.m_cause, QStringLiteral("키 또는 인증 정보가 올바르지 않습니다."));
    QCOMPARE(error.m_serverResponse, QStringLiteral("{\"error\":\"invalid_client\"}"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
}

void SageMallHttpTest::detailMessageJoinsDetailAndAddsServerResponseOnlyWhenPresent()
{
    SageMallFetchErrorDto error;
    error.m_cause = QStringLiteral("쿠팡 발주서의 수량을 읽을 수 없습니다.");
    error.m_detail = QStringLiteral("Key=shippingCount Value=1.5 (number)");

    QCOMPARE(SageMallHttp::detailMessage(error),
             QStringLiteral("쿠팡 발주서의 수량을 읽을 수 없습니다. Key=shippingCount Value=1.5 (number)"));

    error.m_serverResponse = QStringLiteral("{}");

    QCOMPARE(
        SageMallHttp::detailMessage(error),
        QStringLiteral("쿠팡 발주서의 수량을 읽을 수 없습니다. Key=shippingCount Value=1.5 (number)\n\n서버 응답: {}"));
}

void SageMallHttpTest::isTransientFailureCoversServerErrorAndNetworkError_data()
{
    QTest::addColumn<int>("status");
    QTest::addColumn<bool>("isCanceled");
    QTest::addColumn<bool>("isHeld");
    QTest::addColumn<bool>("isTransient");

    QTest::newRow("network") << 0 << false << false << true;
    QTest::newRow("500") << 500 << false << false << true;
    QTest::newRow("503") << 503 << false << false << true;
    QTest::newRow("599") << 599 << false << false << true;
    QTest::newRow("200") << 200 << false << false << false;
    QTest::newRow("400") << 400 << false << false << false;
    QTest::newRow("404") << 404 << false << false << false;
    QTest::newRow("429") << 429 << false << false << false;
    QTest::newRow("600") << 600 << false << false << false;
    QTest::newRow("canceled") << 0 << true << false << false;
    QTest::newRow("held") << 0 << false << true << false;
}

void SageMallHttpTest::isTransientFailureCoversServerErrorAndNetworkError()
{
    QFETCH(int, status);
    QFETCH(bool, isCanceled);
    QFETCH(bool, isHeld);
    QFETCH(bool, isTransient);
    SageMallHttpReply reply;
    reply.m_status = status;
    reply.m_isCanceled = isCanceled;
    if (isHeld) {
        reply.m_rateLimitHoldRemainingMs = 16000;
    }

    QCOMPARE(SageMallHttp::isTransientFailure(reply), isTransient);
}

void SageMallHttpTest::readAccessTokenReadsTokenField()
{
    SageMallHttpReply reply;
    reply.m_status = 200;
    reply.m_body = QByteArray("{\"access_token\":\"token-1\",\"expires_in\":10800}");
    QString accessToken;
    SageMallFetchErrorDto error;

    QVERIFY(SageMallHttp::readAccessToken(reply, accessToken, error));
    QCOMPARE(accessToken, QStringLiteral("token-1"));
    QVERIFY(error.m_cause.isEmpty());
    QVERIFY(error.m_serverResponse.isEmpty());
}

void SageMallHttpTest::readAccessTokenFailsWithoutToken()
{
    SageMallHttpReply reply;
    reply.m_status = 200;
    reply.m_body = QByteArray("{\"error\":\"invalid\"}");
    QString accessToken;
    SageMallFetchErrorDto error;

    QVERIFY(!SageMallHttp::readAccessToken(reply, accessToken, error));
    QCOMPARE(error.m_cause, QStringLiteral("토큰 응답에 access_token 값이 없습니다."));
    QCOMPARE(error.m_serverResponse, QStringLiteral("{\"error\":\"invalid\"}"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::Raw);
}

void SageMallHttpTest::responseErrorKeepsRawBodyOrMarksEmptyBodyMissing()
{
    const SageMallFetchErrorDto rawError = SageMallHttp::responseError(
        QStringLiteral("쿠팡 발주서 응답을 읽을 수 없습니다."), QString(), QByteArray("<html>busy</html>"));
    QCOMPARE(rawError.m_cause, QStringLiteral("쿠팡 발주서 응답을 읽을 수 없습니다."));
    QCOMPARE(rawError.m_serverResponse, QStringLiteral("<html>busy</html>"));
    QCOMPARE(rawError.m_serverResponseState, SageMallServerResponseState::Raw);

    const SageMallFetchErrorDto emptyError =
        SageMallHttp::responseError(QStringLiteral("쿠팡 발주서 응답을 읽을 수 없습니다."), QString(), QByteArray());
    QVERIFY(emptyError.m_serverResponse.isEmpty());
    QCOMPARE(emptyError.m_serverResponseState, SageMallServerResponseState::Missing);
}

void SageMallHttpTest::resolveResponseValueErrorKeepsShortBodyAndMeasuresLongBody_data()
{
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<SageMallServerResponseState>("expectedState");
    QTest::addColumn<QString>("expectedServerResponse");
    QTest::addColumn<std::optional<qint64>>("expectedBytes");

    QTest::newRow("short json") << QByteArray("{\"data\":[]}") << SageMallServerResponseState::Raw
                                << QStringLiteral("{\"data\":[]}") << std::optional<qint64>();
    QTest::newRow("300 characters") << QByteArray(300, 'a') << SageMallServerResponseState::Raw
                                    << QString(300, QLatin1Char('a')) << std::optional<qint64>();
    QTest::newRow("301 characters") << QByteArray(301, 'a') << SageMallServerResponseState::TooLong << QString()
                                    << std::optional<qint64>(301);
    QTest::newRow("300 korean characters are 900 bytes")
        << QString(300, QChar(0xAC00)).toUtf8() << SageMallServerResponseState::Raw << QString(300, QChar(0xAC00))
        << std::optional<qint64>();
    QTest::newRow("long secret masked to short")
        << QByteArray("{\"access_token\":\"") + QByteArray(400, 'x') + QByteArray("\"}")
        << SageMallServerResponseState::Raw << QStringLiteral("{\"access_token\":\"****\"}") << std::optional<qint64>();
    QTest::newRow("412 KB") << QByteArray(421888, 'a') << SageMallServerResponseState::TooLong << QString()
                            << std::optional<qint64>(421888);
}

void SageMallHttpTest::resolveResponseValueErrorKeepsShortBodyAndMeasuresLongBody()
{
    QFETCH(QByteArray, body);
    QFETCH(SageMallServerResponseState, expectedState);
    QFETCH(QString, expectedServerResponse);
    QFETCH(std::optional<qint64>, expectedBytes);
    SageMallFetchErrorDto error;
    error.m_serverResponseState = SageMallServerResponseState::TooLong;

    SageMallHttp::resolveResponseValueError(error, body);

    QCOMPARE(error.m_serverResponseState, expectedState);
    QCOMPARE(error.m_serverResponse, expectedServerResponse);
    QCOMPARE(error.m_serverResponseBytes, expectedBytes);
}

void SageMallHttpTest::resolveResponseValueErrorLeavesOtherStates()
{
    const QByteArray body(421888, 'a');
    SageMallFetchErrorDto rawError = SageMallHttp::responseError(QStringLiteral("cause"), QString(), QByteArray("{}"));
    SageMallHttp::resolveResponseValueError(rawError, body);
    QVERIFY(!rawError.m_serverResponseBytes.has_value());
    QCOMPARE(rawError.m_serverResponseState, SageMallServerResponseState::Raw);
    QCOMPARE(rawError.m_serverResponse, QStringLiteral("{}"));

    SageMallFetchErrorDto combinedError;
    combinedError.m_serverResponseState = SageMallServerResponseState::Combined;
    SageMallHttp::resolveResponseValueError(combinedError, body);
    QCOMPARE(combinedError.m_serverResponseState, SageMallServerResponseState::Combined);
    QVERIFY(!combinedError.m_serverResponseBytes.has_value());

    SageMallFetchErrorDto appError;
    appError.m_serverResponseState = SageMallServerResponseState::NotApplicable;
    SageMallHttp::resolveResponseValueError(appError, body);
    QCOMPARE(appError.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QVERIFY(!appError.m_serverResponseBytes.has_value());
}

void SageMallHttpTest::readAccessTokenMasksSecretsInServerResponse()
{
    SageMallHttpReply reply;
    reply.m_status = 200;
    reply.m_body = QByteArray("{\"token_type\":\"bearer\",\"refresh_token\":\"refresh-1\"}");
    QString accessToken;
    SageMallFetchErrorDto error;

    QVERIFY(!SageMallHttp::readAccessToken(reply, accessToken, error));
    QCOMPARE(error.m_serverResponse, QStringLiteral("{\"token_type\":\"bearer\",\"refresh_token\":\"****\"}"));
}

void SageMallHttpTest::maskedSecretsHidesSecretValues_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("expected");

    QTest::newRow("json") << QStringLiteral("{\"access_token\":\"token-1\",\"expires_in\":10800}")
                          << QStringLiteral("{\"access_token\":\"****\",\"expires_in\":10800}");
    QTest::newRow("json with spaces") << QStringLiteral("{ \"client_secret\" : \"secret-1\" }")
                                      << QStringLiteral("{ \"client_secret\" : \"****\" }");
    QTest::newRow("json escaped quote") << QStringLiteral(R"({"refresh_token":"a\"b","code":1})")
                                        << QStringLiteral(R"({"refresh_token":"****","code":1})");
    QTest::newRow("json several keys")
        << QStringLiteral("{\"access_token\":\"a-1\",\"refresh_token\":\"r-1\",\"client_secret_sign\":\"s-1\","
                          "\"refresh_token_expires_at\":\"2026-11-30T00:00:00\"}")
        << QStringLiteral("{\"access_token\":\"****\",\"refresh_token\":\"****\",\"client_secret_sign\":\"****\","
                          "\"refresh_token_expires_at\":\"2026-11-30T00:00:00\"}");
    QTest::newRow("json cut value") << QStringLiteral("{\"code\":401,\"access_token\":\"abc")
                                    << QStringLiteral("{\"code\":401,\"access_token\":\"****");
    QTest::newRow("json cut value after other secret")
        << QStringLiteral("{\"refresh_token\":\"r-1\",\"message\":\"m-1\",\"access_token\":\"abc")
        << QStringLiteral("{\"refresh_token\":\"****\",\"message\":\"m-1\",\"access_token\":\"****");
    QTest::newRow("json cut value ending in backslash")
        << QStringLiteral(R"({"access_token":"ab\)") << QStringLiteral(R"({"access_token":"****)");
    QTest::newRow("form") << QStringLiteral("grant_type=refresh_token&refresh_token=r-1&client_secret=s-1")
                          << QStringLiteral("grant_type=refresh_token&refresh_token=****&client_secret=****");
    QTest::newRow("query in message")
        << QStringLiteral("Invalid request: /oauth2/token?client_id=c-1&client_secret_sign=JDJhJDA0&timestamp=1")
        << QStringLiteral("Invalid request: /oauth2/token?client_id=c-1&client_secret_sign=****&timestamp=1");
    QTest::newRow("signed header")
        << QStringLiteral("CEA algorithm=HmacSHA256, access-key=ak-1, signed-date=261020T010000Z, signature=abc123")
        << QStringLiteral("CEA algorithm=HmacSHA256, access-key=ak-1, signed-date=261020T010000Z, signature=****");
    QTest::newRow("authorization header line") << QStringLiteral("Authorization: Bearer token-1\nHost: example")
                                               << QStringLiteral("Authorization: ****\nHost: example");
    QTest::newRow("authorization json") << QStringLiteral("{\"headers\":{\"authorization\":\"Basic YTpi\"}}")
                                        << QStringLiteral("{\"headers\":{\"authorization\":\"****\"}}");
}

void SageMallHttpTest::maskedSecretsHidesSecretValues()
{
    QFETCH(QString, text);
    QFETCH(QString, expected);

    QCOMPARE(SageMallHttp::maskedSecrets(text), expected);
}

void SageMallHttpTest::maskedSecretsKeepsTextWithoutSecrets()
{
    const QString text = QStringLiteral(
        "{\"code\":400,\"message\":\"startTime/endTime not valid\",\"token_type\":\"bearer\",\"expires_in\":10800}");

    QCOMPARE(SageMallHttp::maskedSecrets(text), text);
    QCOMPARE(SageMallHttp::maskedSecrets(QStringLiteral("<html><body>502 Bad Gateway</body></html>")),
             QStringLiteral("<html><body>502 Bad Gateway</body></html>"));
}

void SageMallHttpTest::failureErrorMasksSecretsInServerResponse()
{
    SageMallHttpReply reply;
    reply.m_status = 400;
    reply.m_body = QByteArray("{\"error\":\"invalid_grant\",\"refresh_token\":\"r-1\"}");

    const SageMallFetchErrorDto error = SageMallHttp::tokenFailureError(reply);

    QCOMPARE(error.m_serverResponse, QStringLiteral("{\"error\":\"invalid_grant\",\"refresh_token\":\"****\"}"));
}

void SageMallHttpTest::serverResponsePreviewMasksBeforeCuttingToPreview()
{
    const QByteArray body = QByteArray(280, 'x') + QByteArray("\"access_token\":\"abcdefghijklmnopqrstuvwxyz\"}");

    const QString preview = SageMallHttp::serverResponsePreview(body);

    QCOMPARE(preview.size(), 300);
    QVERIFY(preview.endsWith(QStringLiteral("\"access_token\":\"****")));
    QVERIFY(!preview.contains(QStringLiteral("abcd")));
}

void SageMallHttpTest::formBodyPercentEncodesKeysAndValues()
{
    QCOMPARE(SageMallHttp::formBody(
                 {{QStringLiteral("sign"), QStringLiteral("x+y/=")}, {QStringLiteral("b c"), QStringLiteral("1")}}),
             QByteArray("sign=x%2By%2F%3D&b%20c=1"));
}

void SageMallHttpTest::rateLimitHeadersKeepOnlyLimitHeadersInDefinedOrder()
{
    const QList<std::pair<QByteArray, QByteArray>> rawHeaders = {
        {QByteArray("Content-Type"), QByteArray("application/json")},
        {QByteArray("x-cafe24-call-usage"), QByteArray("12")},
        {QByteArray("Set-Cookie"), QByteArray("session=secret")},
        {QByteArray("X-Api-Call-Limit"), QByteArray("8/40")},
        {QByteArray("GNCP-GW-RateLimit-Remaining"), QByteArray("1")}};

    const QList<std::pair<QByteArray, QByteArray>> headers = SageMallHttp::rateLimitHeaders(rawHeaders);

    QCOMPARE(headers.size(), 3);
    QCOMPARE(headers.at(0), std::make_pair(QByteArray("GNCP-GW-RateLimit-Remaining"), QByteArray("1")));
    QCOMPARE(headers.at(1), std::make_pair(QByteArray("X-Api-Call-Limit"), QByteArray("8/40")));
    QCOMPARE(headers.at(2), std::make_pair(QByteArray("X-Cafe24-Call-Usage"), QByteArray("12")));
}

void SageMallHttpTest::rateLimitHeadersKeepCafe24AnalyticsTokenBucketHeaders()
{
    const QList<std::pair<QByteArray, QByteArray>> rawHeaders = {
        {QByteArray("x-ratelimit-replenish-rate"), QByteArray("2")},
        {QByteArray("X-RateLimit-Burst-Capacity"), QByteArray("40")},
        {QByteArray("X-RateLimit-Requested-Tokens"), QByteArray("1")},
        {QByteArray("X-RateLimit-Remaining"), QByteArray("39")}};

    const QList<std::pair<QByteArray, QByteArray>> headers = SageMallHttp::rateLimitHeaders(rawHeaders);

    QCOMPARE(headers.size(), 4);
    QCOMPARE(headers.at(0), std::make_pair(QByteArray("X-RateLimit-Remaining"), QByteArray("39")));
    QCOMPARE(headers.at(1), std::make_pair(QByteArray("X-RateLimit-Requested-Tokens"), QByteArray("1")));
    QCOMPARE(headers.at(2), std::make_pair(QByteArray("X-RateLimit-Burst-Capacity"), QByteArray("40")));
    QCOMPARE(headers.at(3), std::make_pair(QByteArray("X-RateLimit-Replenish-Rate"), QByteArray("2")));
}

void SageMallHttpTest::retryDecisionFollowsRateLimitRule_data()
{
    QTest::addColumn<int>("status");
    QTest::addColumn<QByteArray>("headerName");
    QTest::addColumn<QByteArray>("headerValue");
    QTest::addColumn<bool>("isRateLimited");
    QTest::addColumn<qint64>("waitMs");
    QTest::addColumn<bool>("canRetry");

    QTest::newRow("not 429") << 200 << QByteArray("Retry-After") << QByteArray("3") << false << SAGE_TEST_NO_WAIT
                             << false;
    QTest::newRow("Retry-After 3") << 429 << QByteArray("Retry-After") << QByteArray("3") << true
                                   << static_cast<qint64>(3000) << true;
    QTest::newRow("X-Cafe24-Call-Remain 2")
        << 429 << QByteArray("X-Cafe24-Call-Remain") << QByteArray("2") << true << static_cast<qint64>(2000) << true;
    QTest::newRow("X-Cafe24-Time-Remain 4")
        << 429 << QByteArray("X-Cafe24-Time-Remain") << QByteArray("4") << true << static_cast<qint64>(4000) << true;
    QTest::newRow("zero seconds") << 429 << QByteArray("X-Cafe24-Call-Remain") << QByteArray("0") << true
                                  << static_cast<qint64>(0) << true;
    QTest::newRow("wait 15 seconds") << 429 << QByteArray("Retry-After") << QByteArray("15") << true
                                     << static_cast<qint64>(15000) << true;
    QTest::newRow("wait over 15 seconds")
        << 429 << QByteArray("Retry-After") << QByteArray("16") << true << static_cast<qint64>(16000) << false;
    QTest::newRow("no header") << 429 << QByteArray() << QByteArray() << true << SAGE_TEST_NO_WAIT << false;
    QTest::newRow("other limit header only")
        << 429 << QByteArray("X-Api-Call-Limit") << QByteArray("40/40") << true << SAGE_TEST_NO_WAIT << false;
    QTest::newRow("analytics token bucket header only")
        << 429 << QByteArray("X-RateLimit-Remaining") << QByteArray("0") << true << SAGE_TEST_NO_WAIT << false;
    QTest::newRow("date instead of seconds")
        << 429 << QByteArray("Retry-After") << QByteArray("Wed, 11 Nov 2026 09:00:00 GMT") << true << SAGE_TEST_NO_WAIT
        << false;
    QTest::newRow("negative seconds") << 429 << QByteArray("Retry-After") << QByteArray("-1") << true
                                      << SAGE_TEST_NO_WAIT << false;
}

void SageMallHttpTest::retryDecisionFollowsRateLimitRule()
{
    QFETCH(int, status);
    QFETCH(QByteArray, headerName);
    QFETCH(QByteArray, headerValue);
    QFETCH(bool, isRateLimited);
    QFETCH(qint64, waitMs);
    QFETCH(bool, canRetry);
    SageMallHttpReply reply;
    reply.m_status = status;
    if (!headerName.isEmpty()) {
        reply.m_rateLimitHeaders = {{headerName, headerValue}};
    }

    const SageMallRetryDecision decision = SageMallHttp::retryDecision(reply);

    QCOMPARE(decision.m_isRateLimited, isRateLimited);
    QCOMPARE(decision.m_waitMs.value_or(SAGE_TEST_NO_WAIT), waitMs);
    QCOMPARE(decision.m_canRetry, canRetry);
}

void SageMallHttpTest::retryDecisionWaitsLongerOfBothHeaders()
{
    SageMallHttpReply reply;
    reply.m_status = 429;
    reply.m_rateLimitHeaders = {{QByteArray("X-Cafe24-Call-Remain"), QByteArray("5")},
                                {QByteArray("Retry-After"), QByteArray("2")}};

    const SageMallRetryDecision decision = SageMallHttp::retryDecision(reply);

    QVERIFY(decision.m_isRateLimited);
    QCOMPARE(decision.m_waitMs.value_or(SAGE_TEST_NO_WAIT), static_cast<qint64>(5000));
    QVERIFY(decision.m_canRetry);
}

void SageMallHttpTest::retryDecisionWaitsTimeRemainWhenCallRemainIsZero()
{
    SageMallHttpReply reply;
    reply.m_status = 429;
    reply.m_rateLimitHeaders = {{QByteArray("X-Cafe24-Call-Remain"), QByteArray("0")},
                                {QByteArray("X-Cafe24-Time-Remain"), QByteArray("3")}};

    const SageMallRetryDecision decision = SageMallHttp::retryDecision(reply);

    QVERIFY(decision.m_isRateLimited);
    QCOMPARE(decision.m_waitMs.value_or(SAGE_TEST_NO_WAIT), static_cast<qint64>(3000));
    QVERIFY(decision.m_canRetry);
}

void SageMallHttpTest::retryWaitHeadersAreKeptAsRateLimitHeaders()
{
    for (const QByteArray& headerName : SAGE_MALL_RETRY_WAIT_HEADERS) {
        QVERIFY2(SAGE_MALL_RATE_LIMIT_HEADERS.contains(headerName), headerName.constData());
    }
}

void SageMallHttpTest::getRetriesOnceAfterRetryAfterAndSucceeds()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_RETRY_AFTER_ONE, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    int buildCount = 0;
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallHttpReply reply = SageMallHttp::get(
        [&server, &buildCount]() {
            ++buildCount;
            QNetworkRequest request = localServerRequest(server);
            request.setRawHeader("X-Test-Build", QByteArray::number(buildCount));
            return request;
        },
        SageMall::Cafe24, limiter, []() { return false; });

    QVERIFY(!reply.m_isCanceled);
    QCOMPARE(reply.m_status, 200);
    QCOMPARE(reply.m_body, QByteArray("{\"ok\":true}"));
    QCOMPARE(served.m_connectionCount, 2);
    QCOMPARE(buildCount, 2);
    QCOMPARE(served.m_requests.size(), 2);
    QVERIFY(served.m_requests.at(0).contains("X-Test-Build: 1"));
    QVERIFY(served.m_requests.at(1).contains("X-Test-Build: 2"));
    QVERIFY2(elapsed.elapsed() >= SAGE_TEST_RETRY_AFTER_ONE_SECOND_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallHttpTest::getFailsWhenRetryIsAlsoRateLimited()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_RETRY_AFTER_ONE, SAGE_TEST_RATE_LIMITED_RETRY_AFTER_ONE}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });

    QVERIFY(!reply.m_isCanceled);
    QCOMPARE(reply.m_status, 429);
    QCOMPARE(served.m_connectionCount, 2);
    QVERIFY(SageMallHttp::failureMessage(reply).startsWith(QStringLiteral("연결 실패 (HTTP 429)")));
}

void SageMallHttpTest::getDoesNotRetryWithoutWaitHeader()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_WITHOUT_WAIT, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });

    QCOMPARE(reply.m_status, 429);
    QCOMPARE(served.m_connectionCount, 1);
}

void SageMallHttpTest::getEndsSoonWhenCanceledDuringRetryWait()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_RETRY_AFTER_TEN, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply =
        SageMallHttp::get([&server]() { return localServerRequest(server); }, SageMall::Cafe24, limiter,
                          [&served]() {
                              return served.m_sinceFirstResponse.isValid() &&
                                     served.m_sinceFirstResponse.hasExpired(SAGE_TEST_CANCEL_AFTER_MS);
                          });

    const qint64 sinceFirstResponseMs = served.m_sinceFirstResponse.elapsed();
    QVERIFY(reply.m_isCanceled);
    QCOMPARE(served.m_connectionCount, 1);
    QVERIFY2(sinceFirstResponseMs < SAGE_TEST_CANCELED_REQUEST_LIMIT_MS,
             qPrintable(QString::number(sinceFirstResponseMs)));
}

void SageMallHttpTest::getRetryWaitsRequestIntervalAgain()
{
    static_assert(SAGE_TEST_RETRY_AFTER_ONE_SECOND_MS < SAGE_TEST_REQUEST_INTERVAL_MS);
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_RETRY_AFTER_ONE, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter({{SageMall::Cafe24, SAGE_TEST_REQUEST_INTERVAL_MS}},
                                   QMap<SageMall, SageMallErrorHoldRule>());
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });

    QCOMPARE(reply.m_status, 200);
    QCOMPARE(served.m_connectionCount, 2);
    QVERIFY2(elapsed.elapsed() >= SAGE_TEST_REQUEST_INTERVAL_MS, qPrintable(QString::number(elapsed.elapsed())));
}

void SageMallHttpTest::rateLimitedReplyHoldsOtherRequestOfSameMall()
{
    static_assert(SAGE_TEST_OTHER_REQUEST_DELAY_MS < SAGE_TEST_RETRY_AFTER_ONE_SECOND_MS);
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_RETRY_AFTER_ONE, SAGE_TEST_OK, SAGE_TEST_OK}, served);
    const QNetworkRequest request = localServerRequest(server);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    SageMallHttpReply rateLimitedGetReply;
    SageMallHttpReply otherGetReply;
    QAtomicInt finishedGetCount;
    QThreadPool pool;
    pool.setMaxThreadCount(SAGE_TEST_CONCURRENT_GET_COUNT);

    pool.start([&rateLimitedGetReply, &finishedGetCount, &limiter, request]() {
        rateLimitedGetReply =
            SageMallHttp::get([request]() { return request; }, SageMall::Cafe24, limiter, []() { return false; });
        finishedGetCount.fetchAndAddRelease(1);
    });
    QVERIFY(
        QTest::qWaitFor([&served]() { return served.m_sinceFirstResponse.isValid(); }, SAGE_TEST_GETS_DONE_LIMIT_MS));
    QTest::qWait(SAGE_TEST_OTHER_REQUEST_DELAY_MS);
    pool.start([&otherGetReply, &finishedGetCount, &limiter, request]() {
        otherGetReply =
            SageMallHttp::get([request]() { return request; }, SageMall::Cafe24, limiter, []() { return false; });
        finishedGetCount.fetchAndAddRelease(1);
    });
    QVERIFY(QTest::qWaitFor(
        [&finishedGetCount]() { return finishedGetCount.loadAcquire() == SAGE_TEST_CONCURRENT_GET_COUNT; },
        SAGE_TEST_GETS_DONE_LIMIT_MS));
    pool.waitForDone();

    QCOMPARE(rateLimitedGetReply.m_status, 200);
    QCOMPARE(otherGetReply.m_status, 200);
    QCOMPARE(served.m_requestTimesMs.size(), 3);
    QVERIFY2(served.m_requestTimesMs.at(1) >= SAGE_TEST_RETRY_AFTER_ONE_SECOND_MS,
             qPrintable(QString::number(served.m_requestTimesMs.at(1))));
    QVERIFY2(served.m_requestTimesMs.at(2) >= SAGE_TEST_RETRY_AFTER_ONE_SECOND_MS,
             qPrintable(QString::number(served.m_requestTimesMs.at(2))));
}

void SageMallHttpTest::getHoldsMallWithoutRetryWhenWaitIsOverLimit()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_RETRY_AFTER_SIXTEEN, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });
    const QDeadlineTimer cancelDeadline(SAGE_TEST_HELD_TURN_CHECK_MS);
    qint64 holdRemainingMs = 0;
    const SageMallTurnResult turn = limiter.waitForTurn(
        SageMall::Cafe24, [&cancelDeadline]() { return cancelDeadline.hasExpired(); }, holdRemainingMs);

    QVERIFY(!reply.m_isCanceled);
    QCOMPARE(reply.m_status, 429);
    QVERIFY(!reply.m_rateLimitHoldRemainingMs.has_value());
    QCOMPARE(served.m_connectionCount, 1);
    QCOMPARE(turn, SageMallTurnResult::Held);
    QVERIFY2(holdRemainingMs > SAGE_MALL_RETRY_WAIT_MAX_MS, qPrintable(QString::number(holdRemainingMs)));
}

void SageMallHttpTest::getHoldsMallAgainWhenRetryIsAlsoRateLimited()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_RETRY_AFTER_ONE, SAGE_TEST_RATE_LIMITED_RETRY_AFTER_ONE}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });
    const QDeadlineTimer cancelDeadline(SAGE_TEST_HELD_TURN_CHECK_MS);
    qint64 holdRemainingMs = 0;
    const SageMallTurnResult turn = limiter.waitForTurn(
        SageMall::Cafe24, [&cancelDeadline]() { return cancelDeadline.hasExpired(); }, holdRemainingMs);

    QCOMPARE(reply.m_status, 429);
    QCOMPARE(served.m_connectionCount, 2);
    QCOMPARE(turn, SageMallTurnResult::Canceled);
}

void SageMallHttpTest::getWithoutWaitHeaderDoesNotHoldMall()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_WITHOUT_WAIT, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });
    const QDeadlineTimer cancelDeadline(SAGE_TEST_HELD_TURN_CHECK_MS);
    qint64 holdRemainingMs = 0;
    const SageMallTurnResult turn = limiter.waitForTurn(
        SageMall::Cafe24, [&cancelDeadline]() { return cancelDeadline.hasExpired(); }, holdRemainingMs);

    QCOMPARE(reply.m_status, 429);
    QCOMPARE(served.m_connectionCount, 1);
    QCOMPARE(turn, SageMallTurnResult::Ready);
}

void SageMallHttpTest::getOfMallHeldOverLimitFailsAtOnceWithoutSending()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_RETRY_AFTER_SIXTEEN, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageMallHttpReply rateLimitedReply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                                 SageMall::Cafe24, limiter, []() { return false; });
    QCOMPARE(rateLimitedReply.m_status, 429);
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallHttpReply heldReply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                          SageMall::Cafe24, limiter, []() { return false; });

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_HELD_GET_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
    QVERIFY(!heldReply.m_isCanceled);
    QCOMPARE(heldReply.m_status, 0);
    QVERIFY(heldReply.m_rateLimitHoldRemainingMs.has_value());
    QVERIFY2(heldReply.m_rateLimitHoldRemainingMs.value() > SAGE_MALL_RETRY_WAIT_MAX_MS,
             qPrintable(QString::number(heldReply.m_rateLimitHoldRemainingMs.value())));
    QCOMPARE(served.m_connectionCount, 1);
    QCOMPARE(SageMallHttp::failureMessage(heldReply),
             QStringLiteral("요청 제한으로 16초 뒤에 다시 요청할 수 있습니다."));
}

void SageMallHttpTest::coupangErrorsOverAllowedCountFailNextGetAtOnceWithoutSending()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_BAD_REQUEST}, served);
    SageMallRequestLimiter limiter(
        QMap<SageMall, int>(),
        {{SageMall::Coupang, {SAGE_TEST_ALLOWED_ERRORS, SAGE_TEST_LONG_ERROR_WINDOW_MS, SAGE_TEST_ERROR_HOLD_MS}}});
    for (int errorIndex = 0; errorIndex <= SAGE_TEST_ALLOWED_ERRORS; ++errorIndex) {
        const SageMallHttpReply errorReply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                               SageMall::Coupang, limiter, []() { return false; });
        QCOMPARE(errorReply.m_status, 400);
    }
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallHttpReply heldReply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                          SageMall::Coupang, limiter, []() { return false; });

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_HELD_GET_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
    QCOMPARE(served.m_connectionCount, SAGE_TEST_ALLOWED_ERRORS + 1);
    QVERIFY(!heldReply.m_isCanceled);
    QCOMPARE(heldReply.m_status, 0);
    QVERIFY(heldReply.m_rateLimitHoldRemainingMs.has_value());
    QCOMPARE(SageMallHttp::failureMessage(heldReply),
             QStringLiteral("요청 제한으로 600초 뒤에 다시 요청할 수 있습니다."));
}

void SageMallHttpTest::canceledCoupangGetIsNotCountedAsError()
{
    QTcpServer silentServer;
    QVERIFY(silentServer.listen(QHostAddress::LocalHost));
    QTcpServer respondingServer;
    QVERIFY(respondingServer.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(respondingServer, {SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter(QMap<SageMall, int>(), coupangHoldOnFirstErrorRules());
    const QDeadlineTimer cancelDeadline(SAGE_TEST_CANCEL_AFTER_MS);
    const SageMallHttpReply canceledReply =
        SageMallHttp::get([&silentServer]() { return localServerRequest(silentServer); }, SageMall::Coupang, limiter,
                          [&cancelDeadline]() { return cancelDeadline.hasExpired(); });
    QVERIFY(canceledReply.m_isCanceled);

    const SageMallHttpReply nextReply =
        SageMallHttp::get([&respondingServer]() { return localServerRequest(respondingServer); }, SageMall::Coupang,
                          limiter, []() { return false; });

    QVERIFY(!nextReply.m_rateLimitHoldRemainingMs.has_value());
    QCOMPARE(nextReply.m_status, 200);
    QCOMPARE(served.m_connectionCount, 1);
}

void SageMallHttpTest::coupangNetworkErrorIsCountedAsError()
{
    QTcpServer closedServer;
    QVERIFY(closedServer.listen(QHostAddress::LocalHost));
    const quint16 closedPort = closedServer.serverPort();
    closedServer.close();
    SageMallRequestLimiter limiter(QMap<SageMall, int>(), coupangHoldOnFirstErrorRules());
    const SageMallHttpReply networkErrorReply = SageMallHttp::get(
        [closedPort]() { return localPortRequest(closedPort); }, SageMall::Coupang, limiter, []() { return false; });
    QVERIFY(!networkErrorReply.m_isCanceled);
    QVERIFY(!networkErrorReply.m_rateLimitHoldRemainingMs.has_value());
    QCOMPARE(networkErrorReply.m_status, 0);
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallHttpReply heldReply = SageMallHttp::get([closedPort]() { return localPortRequest(closedPort); },
                                                          SageMall::Coupang, limiter, []() { return false; });

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_HELD_GET_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
    QVERIFY(!heldReply.m_isCanceled);
    QVERIFY(heldReply.m_rateLimitHoldRemainingMs.has_value());
}

void SageMallHttpTest::coupangSuccessIsNotCountedAsError()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_OK, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter(QMap<SageMall, int>(), coupangHoldOnFirstErrorRules());
    const SageMallHttpReply firstReply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                           SageMall::Coupang, limiter, []() { return false; });
    QCOMPARE(firstReply.m_status, 200);

    const SageMallHttpReply nextReply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                          SageMall::Coupang, limiter, []() { return false; });

    QVERIFY(!nextReply.m_rateLimitHoldRemainingMs.has_value());
    QCOMPARE(nextReply.m_status, 200);
    QCOMPARE(served.m_connectionCount, 2);
}

void SageMallHttpTest::postFormRetriesOnceWithNewBodyAndSucceeds()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_RETRY_AFTER_ONE, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    int bodyBuildCount = 0;

    const SageMallHttpReply reply = SageMallHttp::postForm([&server]() { return localServerRequest(server); },
                                                           [&bodyBuildCount]() {
                                                               ++bodyBuildCount;
                                                               return QByteArray("a=1");
                                                           },
                                                           SageMall::Naver, limiter, []() { return false; });

    QVERIFY(!reply.m_isCanceled);
    QCOMPARE(reply.m_status, 200);
    QCOMPARE(served.m_connectionCount, 2);
    QCOMPARE(bodyBuildCount, 2);
}

void SageMallHttpTest::getRetriesOnceAfterServerErrorAndSucceeds()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_SERVER_ERROR, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });

    QCOMPARE(reply.m_status, 200);
    QCOMPARE(reply.m_body, QByteArray("{\"ok\":true}"));
    QCOMPARE(served.m_connectionCount, 2);
}

void SageMallHttpTest::getFailsWhenServerErrorRetryAlsoFails()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_SERVER_ERROR, SAGE_TEST_SERVER_ERROR, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });

    QCOMPARE(reply.m_status, 500);
    QCOMPARE(served.m_connectionCount, 2);
    QVERIFY(SageMallHttp::failureMessage(reply).startsWith(QStringLiteral("연결 실패 (HTTP 500)")));
}

void SageMallHttpTest::getReturnsFirstServerErrorWhenRetryTurnIsHeld()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_SERVER_ERROR, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter(QMap<SageMall, int>(), coupangHoldOnFirstErrorRules());
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Coupang, limiter, []() { return false; });

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_HELD_GET_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
    QCOMPARE(reply.m_status, 500);
    QVERIFY(!reply.m_rateLimitHoldRemainingMs.has_value());
    QVERIFY(!reply.m_isCanceled);
    QCOMPARE(served.m_connectionCount, 1);
    QVERIFY(SageMallHttp::failureMessage(reply).startsWith(QStringLiteral("연결 실패 (HTTP 500)")));
}

void SageMallHttpTest::getDoesNotSendThirdRequestWhenRateLimitRetryGetsServerError()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_RATE_LIMITED_RETRY_AFTER_ONE, SAGE_TEST_SERVER_ERROR, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });

    QCOMPARE(reply.m_status, 500);
    QCOMPARE(served.m_connectionCount, 2);
}

void SageMallHttpTest::serverErrorRetryIsCountedAsAnotherError()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_SERVER_ERROR, SAGE_TEST_SERVER_ERROR, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter(
        QMap<SageMall, int>(),
        {{SageMall::Coupang, {SAGE_TEST_ONE_ALLOWED_ERROR, SAGE_TEST_LONG_ERROR_WINDOW_MS, SAGE_TEST_ERROR_HOLD_MS}}});
    const SageMallHttpReply errorReply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                           SageMall::Coupang, limiter, []() { return false; });
    QCOMPARE(errorReply.m_status, 500);
    QCOMPARE(served.m_connectionCount, 2);
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallHttpReply heldReply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                          SageMall::Coupang, limiter, []() { return false; });

    QVERIFY2(elapsed.elapsed() < SAGE_TEST_HELD_GET_LIMIT_MS, qPrintable(QString::number(elapsed.elapsed())));
    QVERIFY(heldReply.m_rateLimitHoldRemainingMs.has_value());
    QCOMPARE(served.m_connectionCount, 2);
}

void SageMallHttpTest::getDoesNotRetryClientError()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_BAD_REQUEST, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });

    QCOMPARE(reply.m_status, 400);
    QCOMPARE(served.m_connectionCount, 1);
}

void SageMallHttpTest::postFormDoesNotRetryServerError()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_SERVER_ERROR, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply =
        SageMallHttp::postForm([&server]() { return localServerRequest(server); }, []() { return QByteArray("a=1"); },
                               SageMall::Cafe24, limiter, []() { return false; });

    QCOMPARE(reply.m_status, 500);
    QCOMPARE(served.m_connectionCount, 1);
}

void SageMallHttpTest::getRetriesCutBodyOfOkReply()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_TRUNCATED_OK, SAGE_TEST_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });

    QCOMPARE(reply.m_status, 200);
    QCOMPARE(reply.m_body, QByteArray("{\"ok\":true}"));
    QCOMPARE(served.m_connectionCount, 2);
}

void SageMallHttpTest::getReportsCutBodyAsNetworkErrorWhenRetryIsAlsoCut()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageTestServedRequests served;
    serveResponses(server, {SAGE_TEST_TRUNCATED_OK}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply = SageMallHttp::get([&server]() { return localServerRequest(server); },
                                                      SageMall::Cafe24, limiter, []() { return false; });

    QCOMPARE(reply.m_status, 0);
    QVERIFY(!reply.m_isTimedOut);
    QCOMPARE(served.m_connectionCount, 2);
    QCOMPARE(SageMallHttp::failureMessage(reply), QStringLiteral("네트워크 오류: %1").arg(reply.m_networkError));
}

void SageMallHttpTest::postFormReportsTransferTimeout()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply =
        SageMallHttp::postForm([&server]() { return localServerRequest(server); }, []() { return QByteArray("a=1"); },
                               SageMall::Cafe24, limiter, []() { return false; });

    QVERIFY(!reply.m_isCanceled);
    QVERIFY2(reply.m_isTimedOut, qPrintable(reply.m_networkError));
    QCOMPARE(reply.m_status, 0);
    QCOMPARE(SageMallHttp::failureMessage(reply), QStringLiteral("응답 시간 초과 (15초)"));
}

void SageMallHttpTest::getEndsSoonAfterCancelWhileServerDoesNotRespond()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const QDeadlineTimer cancelDeadline(SAGE_TEST_CANCEL_AFTER_MS);
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallHttpReply reply =
        SageMallHttp::get([&server]() { return localServerRequest(server); }, SageMall::Naver, limiter,
                          [&cancelDeadline]() { return cancelDeadline.hasExpired(); });

    const qint64 elapsedMs = elapsed.elapsed();
    QVERIFY(reply.m_isCanceled);
    QCOMPARE(reply.m_status, 0);
    QVERIFY(server.hasPendingConnections());
    QVERIFY2(elapsedMs < SAGE_TEST_CANCELED_REQUEST_LIMIT_MS, qPrintable(QString::number(elapsedMs)));
}

void SageMallHttpTest::alreadyCanceledPostEndsWithoutConnecting()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};

    const SageMallHttpReply reply =
        SageMallHttp::postForm([&server]() { return localServerRequest(server); }, []() { return QByteArray("a=1"); },
                               SageMall::Naver, limiter, []() { return true; });

    QVERIFY(reply.m_isCanceled);
    QCOMPARE(reply.m_status, 0);
    QVERIFY(!server.waitForNewConnection(SAGE_TEST_NO_CONNECTION_WAIT_MS));
}

void SageMallHttpTest::waitForIntervalEndsSoonAfterCancel()
{
    const QDeadlineTimer cancelDeadline(SAGE_TEST_CANCEL_AFTER_MS);
    QElapsedTimer elapsed;
    elapsed.start();

    const bool isWaited =
        SageMallHttp::waitForInterval(15000, [&cancelDeadline]() { return cancelDeadline.hasExpired(); });

    const qint64 elapsedMs = elapsed.elapsed();
    QVERIFY(!isWaited);
    QVERIFY2(elapsedMs < SAGE_TEST_CANCELED_WAIT_LIMIT_MS, qPrintable(QString::number(elapsedMs)));
}

void SageMallHttpTest::waitForIntervalWaitsWholeIntervalWithoutCancel()
{
    QElapsedTimer elapsed;
    elapsed.start();

    const bool isWaited = SageMallHttp::waitForInterval(SAGE_TEST_CANCEL_AFTER_MS, []() { return false; });

    QVERIFY(isWaited);
    QVERIFY(elapsed.elapsed() >= SAGE_TEST_CANCEL_AFTER_MS);
}

QTEST_GUILESS_MAIN(SageMallHttpTest)
#include "SageMallHttpTest.moc"
