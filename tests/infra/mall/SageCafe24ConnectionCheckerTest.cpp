#include "infra/mall/SageCafe24ConnectionChecker.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QUrlQuery>

class SageCafe24ConnectionCheckerTest : public QObject
{
    Q_OBJECT

private slots:
    void authorizationUrlBuildsCafe24Request();
    void rejectsMallIdThatIsNotHostLabel_data();
    void rejectsMallIdThatIsNotHostLabel();
    void checkRejectsBadMallIdBeforeRequest();
    void checkReportsCancelWithoutRequest();
    void authorizationCodeReadsPastedAddress();
    void authorizationCodeKeepsPlainCode();
    void saveCredentialsWritesFieldValuesAndRefreshToken();
    void saveCredentialsOverwritesRefreshTokenEveryTime();
    void saveCredentialsKeepsStoredExpiryWhenResponseHasNone_data();
    void saveCredentialsKeepsStoredExpiryWhenResponseHasNone();
    void saveCredentialsFailsWithoutRefreshTokenAndKeepsStoredValues_data();
    void saveCredentialsFailsWithoutRefreshTokenAndKeepsStoredValues();
    void saveCredentialsReportsUnwritableFile();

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
    const SageCafe24ConnectionChecker checker{QString(), limiter, settingsRepository};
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
    const SageCafe24ConnectionChecker checker{QString(), limiter, settingsRepository};
    QUrl url;
    QString error;

    QVERIFY(!checker.authorizationUrl(values(mallId), url, error));
    QCOMPARE(error, QStringLiteral("쇼핑몰 ID는 영문 · 숫자 · 하이픈(-)만 쓸 수 있습니다."));
}

void SageCafe24ConnectionCheckerTest::checkRejectsBadMallIdBeforeRequest()
{
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageMallSettingsRepository settingsRepository{QString()};
    const SageCafe24ConnectionChecker checker{QString(), limiter, settingsRepository};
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
    const SageCafe24ConnectionChecker checker{QString(), limiter, settingsRepository};
    SageMallProbeFileDto probeFile;
    SageMallCredentialsSaveDto credentialsSave;
    QString error;

    QVERIFY(!checker.check(values(QStringLiteral("myshop")), []() { return true; }, probeFile, credentialsSave, error));
    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=cafe24"));
    QVERIFY(!probeFile.m_isSaved);
    QVERIFY(!credentialsSave.m_isSaved);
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
    const SageCafe24ConnectionChecker checker{QString(), limiter, settingsRepository};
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
    QCOMPARE(settingsRepository.credential(SageMall::Cafe24, QStringLiteral("redirect_uri")).has_value(), false);
}

void SageCafe24ConnectionCheckerTest::saveCredentialsOverwritesRefreshTokenEveryTime()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageCafe24ConnectionChecker checker{QString(), limiter, settingsRepository};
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
    const SageCafe24ConnectionChecker checker{QString(), limiter, settingsRepository};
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
    const SageCafe24ConnectionChecker checker{QString(), limiter, settingsRepository};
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
    const SageCafe24ConnectionChecker checker{QString(), limiter, settingsRepository};
    QString error;

    QVERIFY(!checker.saveCredentials(values(QStringLiteral("myshop")), "{\"refresh_token\":\"refresh-1\"}", error));

    QCOMPARE(error, QStringLiteral("설정 파일 저장 실패. File=%1").arg(filePath));
}

QTEST_APPLESS_MAIN(SageCafe24ConnectionCheckerTest)
#include "SageCafe24ConnectionCheckerTest.moc"
