#include "infra/mall/SageCafe24ConnectionChecker.h"

#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QString>
#include <QStringList>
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
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS);
    const SageCafe24ConnectionChecker checker{QString(), limiter};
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
    QCOMPARE(query.queryItemValue(QStringLiteral("scope")), QStringLiteral("mall.read_order"));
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
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS);
    const SageCafe24ConnectionChecker checker{QString(), limiter};
    QUrl url;
    QString error;

    QVERIFY(!checker.authorizationUrl(values(mallId), url, error));
    QCOMPARE(error, QStringLiteral("쇼핑몰 ID는 영문 · 숫자 · 하이픈(-)만 쓸 수 있습니다."));
}

void SageCafe24ConnectionCheckerTest::checkRejectsBadMallIdBeforeRequest()
{
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS);
    const SageCafe24ConnectionChecker checker{QString(), limiter};
    SageMallProbeFileDto probeFile;
    QString error;

    QVERIFY(!checker.check(values(QStringLiteral("evil.com/x")), []() { return false; }, probeFile, error));
    QCOMPARE(error, QStringLiteral("쇼핑몰 ID는 영문 · 숫자 · 하이픈(-)만 쓸 수 있습니다."));
    QVERIFY(!probeFile.m_isSaved);
}

void SageCafe24ConnectionCheckerTest::checkReportsCancelWithoutRequest()
{
    SageMallRequestLimiter limiter(SAGE_MALL_REQUEST_INTERVALS_MS);
    const SageCafe24ConnectionChecker checker{QString(), limiter};
    SageMallProbeFileDto probeFile;
    QString error;

    QVERIFY(!checker.check(values(QStringLiteral("myshop")), []() { return true; }, probeFile, error));
    QCOMPARE(error, QStringLiteral("요청이 취소되었습니다. Mall=cafe24"));
    QVERIFY(!probeFile.m_isSaved);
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

QTEST_APPLESS_MAIN(SageCafe24ConnectionCheckerTest)
#include "SageCafe24ConnectionCheckerTest.moc"
