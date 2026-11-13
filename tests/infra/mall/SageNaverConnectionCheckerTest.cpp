#include "infra/mall/SageNaverConnectionChecker.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageBcrypt.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QDate>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QUrlQuery>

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
    const SageNaverConnectionChecker checker{QString(), limiter, settingsRepository};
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
    const SageNaverConnectionChecker checker{QString(), limiter, settingsRepository};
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

void SageNaverConnectionCheckerTest::saveCredentialsWritesFieldValuesToMallSection()
{
    const QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const SageMallSettingsRepository settingsRepository(tempDir.filePath(QStringLiteral("sageremy.ini")));
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS, SAGE_MALL_ERROR_HOLD_RULES);
    const SageNaverConnectionChecker checker{QString(), limiter, settingsRepository};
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

QTEST_APPLESS_MAIN(SageNaverConnectionCheckerTest)
#include "SageNaverConnectionCheckerTest.moc"
