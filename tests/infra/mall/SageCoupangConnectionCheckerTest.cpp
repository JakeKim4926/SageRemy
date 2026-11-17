#include "infra/mall/SageCoupangConnectionChecker.h"

#include "SageTestMallServer.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QDate>
#include <QDir>
#include <QHostAddress>
#include <QList>
#include <QMap>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include <utility>

using SageTestMallServer::SageTestServedRequests;
using SageTestMallServer::serveResponses;

namespace {

constexpr int SAGE_TEST_CHECK_REQUEST_COUNT = 1;

QByteArray okResponse(const QByteArray& body)
{
    return QByteArray("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: ") +
           QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
}

QString localHost(const QTcpServer& server)
{
    return QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort());
}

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
    void checkReportsCancelWithoutRequest();
    void checkSavesCredentialsAndProbeFileWhenConnected();
    void checkReportsCancelDuringProbeWithoutProbeFile();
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

void SageCoupangConnectionCheckerTest::checkReportsCancelWithoutRequest()
{
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageMallSettingsRepository settingsRepository{QString()};
    const SageCoupangConnectionChecker checker{SAGE_COUPANG_API_HOST, QString(), limiter, settingsRepository};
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
    serveResponses(server, {okResponse(QByteArray("{}"))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, settingsRepository};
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
    serveResponses(server, {okResponse(QByteArray("{}"))}, served);
    SageMallRequestLimiter limiter{QMap<SageMall, int>(), QMap<SageMall, SageMallErrorHoldRule>()};
    const SageCoupangConnectionChecker checker{localHost(server), probeDir.path(), limiter, settingsRepository};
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

void SageCoupangConnectionCheckerTest::saveCredentialsWritesFieldValuesToMallSection()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageCoupangConnectionChecker checker{SAGE_COUPANG_API_HOST, QString(), limiter, settingsRepository};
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
