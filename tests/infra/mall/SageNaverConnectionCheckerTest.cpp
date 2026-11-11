#include "infra/mall/SageNaverConnectionChecker.h"

#include "infra/mall/SageBcrypt.h"

#include <QByteArray>
#include <QDate>
#include <QString>
#include <QTest>

class SageNaverConnectionCheckerTest : public QObject
{
    Q_OBJECT

private slots:
    void ordersQueryAsksOnePageFromPaymentDayStart();
    void signsClientIdAndTimestampWithBcryptBase64();
    void rejectsSecretThatIsNotBcryptSalt();
    void checkReportsBadSecretBeforeRequest();
    void checkReportsCancelWithoutRequest();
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

void SageNaverConnectionCheckerTest::checkReportsBadSecretBeforeRequest()
{
    const SageNaverConnectionChecker checker{QString()};
    SageMallProbeFileDto probeFile;
    QString error;

    QVERIFY(!checker.check(
        {QStringLiteral("client-1"), QStringLiteral("plain-secret")}, []() { return false; }, probeFile, error));
    QVERIFY(error.startsWith(QStringLiteral("Client Secret 형식이 올바르지 않습니다.")));
    QVERIFY(!probeFile.m_isSaved);
}

void SageNaverConnectionCheckerTest::checkReportsCancelWithoutRequest()
{
    const SageNaverConnectionChecker checker{QString()};
    SageMallProbeFileDto probeFile;
    QString error;

    QVERIFY(!checker.check(
        {QStringLiteral("client-1"), QStringLiteral("$2a$04$CCCCCCCCCCCCCCCCCCCCC.")}, []() { return true; }, probeFile,
        error));
    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=naver"));
    QVERIFY(!probeFile.m_isSaved);
}

QTEST_APPLESS_MAIN(SageNaverConnectionCheckerTest)
#include "SageNaverConnectionCheckerTest.moc"
