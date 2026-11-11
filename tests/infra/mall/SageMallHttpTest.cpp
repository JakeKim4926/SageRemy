#include "infra/mall/SageMallHttp.h"

#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QDeadlineTimer>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QLatin1Char>
#include <QList>
#include <QNetworkRequest>
#include <QString>
#include <QTcpServer>
#include <QTest>
#include <QUrl>

#include <utility>

namespace {

constexpr int SAGE_TEST_CANCEL_AFTER_MS = SAGE_MALL_CANCEL_POLL_MS * 2;
constexpr qint64 SAGE_TEST_CANCELED_REQUEST_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 40;
constexpr int SAGE_TEST_NO_CONNECTION_WAIT_MS = SAGE_MALL_CANCEL_POLL_MS * 4;
constexpr qint64 SAGE_TEST_CANCELED_WAIT_LIMIT_MS = SAGE_MALL_CANCEL_POLL_MS * 6;

QNetworkRequest silentServerRequest(const QTcpServer& server)
{
    return QNetworkRequest(QUrl(QStringLiteral("http://127.0.0.1:%1/").arg(server.serverPort())));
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
    void readAccessTokenReadsTokenField();
    void readAccessTokenFailsWithoutToken();
    void formBodyPercentEncodesKeysAndValues();
    void rateLimitHeadersKeepOnlyLimitHeadersInDefinedOrder();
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
    QTest::newRow("400") << 400 << QByteArray("{}") << QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.");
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

void SageMallHttpTest::readAccessTokenReadsTokenField()
{
    SageMallHttpReply reply;
    reply.m_status = 200;
    reply.m_body = QByteArray("{\"access_token\":\"token-1\",\"expires_in\":10800}");
    QString accessToken;
    QString error;

    QVERIFY(SageMallHttp::readAccessToken(reply, accessToken, error));
    QCOMPARE(accessToken, QStringLiteral("token-1"));
    QVERIFY(error.isEmpty());
}

void SageMallHttpTest::readAccessTokenFailsWithoutToken()
{
    SageMallHttpReply reply;
    reply.m_status = 200;
    reply.m_body = QByteArray("{\"error\":\"invalid\"}");
    QString accessToken;
    QString error;

    QVERIFY(!SageMallHttp::readAccessToken(reply, accessToken, error));
    QCOMPARE(error, QStringLiteral("토큰 응답에 access_token 값이 없습니다.\n\n서버 응답: {\"error\":\"invalid\"}"));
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

void SageMallHttpTest::getEndsSoonAfterCancelWhileServerDoesNotRespond()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    const QDeadlineTimer cancelDeadline(SAGE_TEST_CANCEL_AFTER_MS);
    QElapsedTimer elapsed;
    elapsed.start();

    const SageMallHttpReply reply =
        SageMallHttp::get(silentServerRequest(server), [&cancelDeadline]() { return cancelDeadline.hasExpired(); });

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

    const SageMallHttpReply reply =
        SageMallHttp::postForm(silentServerRequest(server), QByteArray("a=1"), []() { return true; });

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
