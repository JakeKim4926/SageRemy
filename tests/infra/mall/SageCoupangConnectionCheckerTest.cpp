#include "infra/mall/SageCoupangConnectionChecker.h"

#include <QByteArray>
#include <QDate>
#include <QString>
#include <QTest>

class SageCoupangConnectionCheckerTest : public QObject
{
    Q_OBJECT

private slots:
    void buildsOrdersPathAndQuery();
    void signsDateMethodPathAndQuery();
    void authorizationUsesHmacSha256Hex();
};

void SageCoupangConnectionCheckerTest::buildsOrdersPathAndQuery()
{
    QCOMPARE(SageCoupangConnectionChecker::ordersPath(QStringLiteral("A00012345")),
             QStringLiteral("/v2/providers/openapi/apis/api/v5/vendors/A00012345/ordersheets"));
    QCOMPARE(SageCoupangConnectionChecker::ordersQuery(QDate(2024, 11, 4)),
             QStringLiteral("createdAtFrom=2024-11-04&createdAtTo=2024-11-04&status=ACCEPT&maxPerPage=1"));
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

QTEST_APPLESS_MAIN(SageCoupangConnectionCheckerTest)
#include "SageCoupangConnectionCheckerTest.moc"
