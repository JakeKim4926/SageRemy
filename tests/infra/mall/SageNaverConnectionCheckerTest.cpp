#include "infra/mall/SageNaverConnectionChecker.h"

#include "SageTestMallServer.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageBcrypt.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QDate>
#include <QDir>
#include <QHostAddress>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QUrlQuery>

using SageTestMallServer::SageTestServedRequests;
using SageTestMallServer::serveResponses;

namespace {

const QString SAGE_TEST_CLIENT_SECRET = QStringLiteral("$2a$04$CCCCCCCCCCCCCCCCCCCCC.");
const QByteArray SAGE_TEST_TOKEN_BODY = QByteArray("{\"access_token\":\"token-1\",\"expires_in\":10800}");
constexpr int SAGE_TEST_CHECK_REQUEST_COUNT = 2;

QByteArray okResponse(const QByteArray& body)
{
    return QByteArray("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: ") +
           QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
}

QString localHost(const QTcpServer& server)
{
    return QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort());
}

}

class SageNaverConnectionCheckerTest : public QObject
{
    Q_OBJECT

private slots:
    void ordersQueryAsksOnePageFromPaymentDayStart();
    void signsClientIdAndTimestampWithBcryptBase64();
    void rejectsSecretThatIsNotBcryptSalt();
    void buildTokenRequestBodySignsClientIdWithCurrentTimestamp();
    void buildTokenRequestBodyRejectsSecretThatIsNotBcryptSalt();
    void checkReportsBadSecretBeforeRequest();
    void checkReportsCancelWithoutRequest();
    void checkSavesCredentialsAndProbeFileWhenConnected();
    void checkReportsCancelDuringProbeWithoutProbeFile();
    void saveCredentialsWritesFieldValuesToMallSection();
};

void SageNaverConnectionCheckerTest::ordersQueryAsksOnePageFromPaymentDayStart()
{
    QCOMPARE(SageNaverConnectionChecker::ordersQuery(QDate(2024, 11, 4)),
             QStringLiteral("from=2024-11-04T00%3A00%3A00.000%2B09%3A00&rangeType=PAYED_DATETIME&pageSize=1"));
}

void SageNaverConnectionCheckerTest::signsClientIdAndTimestampWithBcryptBase64()
{
    const QString clientSecret = QStringLiteral("$2a$04$CCCCCCCCCCCCCCCCCCCCC.");
    QByteArray sign;
    QString error;

    QVERIFY2(SageNaverConnectionChecker::clientSecretSign(QStringLiteral("client-1"), clientSecret,
                                                          QStringLiteral("1700000000000"), sign, error),
             qPrintable(error));

    QString expectedHash;
    QVERIFY(SageBcrypt::hash("client-1_1700000000000", clientSecret, expectedHash, error));
    QCOMPARE(sign, expectedHash.toUtf8().toBase64());
    QVERIFY(QByteArray::fromBase64(sign).startsWith("$2a$04$CCCCCCCCCCCCCCCCCCCCC."));
}

void SageNaverConnectionCheckerTest::rejectsSecretThatIsNotBcryptSalt()
{
    QByteArray sign;
    QString error;

    QVERIFY(!SageNaverConnectionChecker::clientSecretSign(QStringLiteral("client-1"), QStringLiteral("plain-secret"),
                                                          QStringLiteral("1700000000000"), sign, error));
    QVERIFY(error.startsWith(QStringLiteral("Client Secret 형식이 올바르지 않습니다.")));
}

void SageNaverConnectionCheckerTest::buildTokenRequestBodySignsClientIdWithCurrentTimestamp()
{
    const QString clientSecret = QStringLiteral("$2a$04$CCCCCCCCCCCCCCCCCCCCC.");
    QByteArray body;
    QString error;

    QVERIFY2(SageNaverConnectionChecker::buildTokenRequestBody(QStringLiteral("client-1"), clientSecret, body, error),
             qPrintable(error));

    const QUrlQuery form(QString::fromLatin1(body));
    QCOMPARE(form.queryItemValue(QStringLiteral("client_id")), QStringLiteral("client-1"));
    QCOMPARE(form.queryItemValue(QStringLiteral("grant_type")), QStringLiteral("client_credentials"));
    QCOMPARE(form.queryItemValue(QStringLiteral("type")), QStringLiteral("SELF"));
    const QString timestamp = form.queryItemValue(QStringLiteral("timestamp"));
    QByteArray expectedSign;
    QVERIFY(SageNaverConnectionChecker::clientSecretSign(QStringLiteral("client-1"), clientSecret, timestamp,
                                                         expectedSign, error));
    QCOMPARE(form.queryItemValue(QStringLiteral("client_secret_sign"), QUrl::FullyDecoded),
             QString::fromLatin1(expectedSign));
}

void SageNaverConnectionCheckerTest::buildTokenRequestBodyRejectsSecretThatIsNotBcryptSalt()
{
    QByteArray body;
    QString error;

    QVERIFY(!SageNaverConnectionChecker::buildTokenRequestBody(QStringLiteral("client-1"),
                                                               QStringLiteral("plain-secret"), body, error));
    QVERIFY(error.startsWith(QStringLiteral("Client Secret 형식이 올바르지 않습니다.")));
    QVERIFY(body.isEmpty());
}

void SageNaverConnectionCheckerTest::checkReportsBadSecretBeforeRequest()
{
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageMallSettingsRepository settingsRepository{QString()};
    const SageNaverConnectionChecker checker{SAGE_NAVER_API_HOST, QString(), limiter, settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(
        {QStringLiteral("client-1"), QStringLiteral("plain-secret")}, []() { return false; }, probeFile,
        credentialsSave, error));
    QVERIFY(error.startsWith(QStringLiteral("Client Secret 형식이 올바르지 않습니다.")));
    QVERIFY(!probeFile.m_isSaved);
    QVERIFY(!credentialsSave.m_isSaved);
}

void SageNaverConnectionCheckerTest::checkReportsCancelWithoutRequest()
{
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageMallSettingsRepository settingsRepository{QString()};
    const SageNaverConnectionChecker checker{SAGE_NAVER_API_HOST, QString(), limiter, settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(
        {QStringLiteral("client-1"), QStringLiteral("$2a$04$CCCCCCCCCCCCCCCCCCCCC.")}, []() { return true; }, probeFile,
        credentialsSave, error));
    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=naver"));
    QVERIFY(!probeFile.m_isSaved);
    QVERIFY(!credentialsSave.m_isSaved);
}

void SageNaverConnectionCheckerTest::checkSavesCredentialsAndProbeFileWhenConnected()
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
    const SageNaverConnectionChecker checker{localHost(server), probeDir.path(), limiter, settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY2(checker.check(
                 {QStringLiteral("client-1"), SAGE_TEST_CLIENT_SECRET}, []() { return false; }, probeFile,
                 credentialsSave, error),
             qPrintable(error));

    QVERIFY(served.m_requests.at(0).startsWith("POST /v1/oauth2/token "));
    QVERIFY(served.m_requests.at(1).startsWith("GET /v1/pay-order/seller/product-orders?"));
    QVERIFY(served.m_requests.at(1).contains("Authorization: Bearer token-1"));
    QVERIFY(served.m_connectionCount > SAGE_TEST_CHECK_REQUEST_COUNT);
    QVERIFY2(credentialsSave.m_isSaved, qPrintable(credentialsSave.m_error));
    QCOMPARE(settingsRepository.credential(SageMall::Naver, QStringLiteral("client_id")).value(),
             QStringLiteral("client-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Naver, QStringLiteral("client_secret")).value(),
             SAGE_TEST_CLIENT_SECRET);
    QVERIFY2(probeFile.m_isSaved, qPrintable(probeFile.m_error));
    QCOMPARE(QDir(probeDir.path()).entryList(QDir::Files), QStringList{probeFile.m_fileName});
}

void SageNaverConnectionCheckerTest::checkReportsCancelDuringProbeWithoutProbeFile()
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
    const SageNaverConnectionChecker checker{localHost(server), probeDir.path(), limiter, settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(
        {QStringLiteral("client-1"), SAGE_TEST_CLIENT_SECRET},
        [&served]() { return served.m_connectionCount > SAGE_TEST_CHECK_REQUEST_COUNT; }, probeFile, credentialsSave,
        error));

    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=naver"));
    QVERIFY(served.m_connectionCount > SAGE_TEST_CHECK_REQUEST_COUNT);
    QVERIFY(!probeFile.m_isSaved);
    QVERIFY(QDir(probeDir.path()).entryList(QDir::Files).isEmpty());
    QVERIFY2(credentialsSave.m_isSaved, qPrintable(credentialsSave.m_error));
    QCOMPARE(settingsRepository.credential(SageMall::Naver, QStringLiteral("client_id")).value(),
             QStringLiteral("client-1"));
}

void SageNaverConnectionCheckerTest::saveCredentialsWritesFieldValuesToMallSection()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageNaverConnectionChecker checker{SAGE_NAVER_API_HOST, QString(), limiter, settingsRepository};
    QString error;

    QVERIFY2(
        checker.saveCredentials({QStringLiteral("client-1"), QStringLiteral("$2a$04$CCCCCCCCCCCCCCCCCCCCC.")}, error),
        qPrintable(error));

    QCOMPARE(settingsRepository.credential(SageMall::Naver, QStringLiteral("client_id")).value(),
             QStringLiteral("client-1"));
    QCOMPARE(settingsRepository.credential(SageMall::Naver, QStringLiteral("client_secret")).value(),
             QStringLiteral("$2a$04$CCCCCCCCCCCCCCCCCCCCC."));
    QCOMPARE(settingsRepository.isLinked(SageMall::Naver), true);
}

QTEST_GUILESS_MAIN(SageNaverConnectionCheckerTest)
#include "SageNaverConnectionCheckerTest.moc"
