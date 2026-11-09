#include "infra/mall/SageBcrypt.h"

#include <QByteArray>
#include <QString>
#include <QTest>

class SageBcryptTest : public QObject
{
    Q_OBJECT

private slots:
    void matchesOpenwallVector_data();
    void matchesOpenwallVector();
    void rejectsBadSetting_data();
    void rejectsBadSetting();
};

void SageBcryptTest::matchesOpenwallVector_data()
{
    QTest::addColumn<QByteArray>("password");
    QTest::addColumn<QString>("expected");

    QTest::newRow("U*U") << QByteArray("U*U")
                         << QStringLiteral("$2a$05$CCCCCCCCCCCCCCCCCCCCC.E5YPO9kmyuRGyh0XouQYb4YMJKvyOeW");
    QTest::newRow("U*U*") << QByteArray("U*U*")
                          << QStringLiteral("$2a$05$CCCCCCCCCCCCCCCCCCCCC.VGOzA784oUp/Z0DY336zx7pLYAy0lwK");
    QTest::newRow("U*U*U") << QByteArray("U*U*U")
                           << QStringLiteral("$2a$05$XXXXXXXXXXXXXXXXXXXXXOAcXxm9kjPGEMsLznoKqmqw7tc8WCx4a");
    QTest::newRow("over 72 bytes") << QByteArray("0123456789abcdefghijklmnopqrstuvwxyz"
                                                 "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
                                                 "chars after 72 are ignored")
                                   << QStringLiteral("$2a$05$abcdefghijklmnopqrstuu5s2v8.iXieOjg/.AySBTTZIIVFJeBui");
    QTest::newRow("empty key") << QByteArray("")
                               << QStringLiteral("$2a$05$CCCCCCCCCCCCCCCCCCCCC.7uG0VCzI2bS7j6ymqJi9CdcdxiRTWNy");
    QTest::newRow("2b 8-bit ff ff a3") << QByteArray("\xff\xff\xa3")
                                       << QStringLiteral(
                                              "$2b$05$/OK.fbVrR/bpIqNJ5ianF.CE5elHaaO4EbggVDjb8P19RukzXSM3e");
    QTest::newRow("2y 8-bit ff ff a3") << QByteArray("\xff\xff\xa3")
                                       << QStringLiteral(
                                              "$2y$05$/OK.fbVrR/bpIqNJ5ianF.CE5elHaaO4EbggVDjb8P19RukzXSM3e");
    QTest::newRow("2a 8-bit a3") << QByteArray("\xa3")
                                 << QStringLiteral("$2a$05$/OK.fbVrR/bpIqNJ5ianF.Sa7shbm4.OzKpvFnX1pQLmQW96oUlCq");
    QTest::newRow("2b 8-bit a3") << QByteArray("\xa3")
                                 << QStringLiteral("$2b$05$/OK.fbVrR/bpIqNJ5ianF.Sa7shbm4.OzKpvFnX1pQLmQW96oUlCq");
    QTest::newRow("2y 8-bit a3") << QByteArray("\xa3")
                                 << QStringLiteral("$2y$05$/OK.fbVrR/bpIqNJ5ianF.Sa7shbm4.OzKpvFnX1pQLmQW96oUlCq");
    QTest::newRow("2y 8-bit mixed") << QByteArray("\xff\xa3"
                                                  "34"
                                                  "\xff\xff\xff\xa3"
                                                  "345")
                                    << QStringLiteral("$2y$05$/OK.fbVrR/bpIqNJ5ianF.o./n25XVfn6oAPaUvHe.Csk4zRfsYPi");
    QTest::newRow("2a 8-bit ff a3 345") << QByteArray("\xff\xa3"
                                                      "345")
                                        << QStringLiteral(
                                               "$2a$05$/OK.fbVrR/bpIqNJ5ianF.nRht2l/HRhr6zmCp9vYUvvsqynflf9e");
    QTest::newRow("2y 8-bit ff a3 345") << QByteArray("\xff\xa3"
                                                      "345")
                                        << QStringLiteral(
                                               "$2y$05$/OK.fbVrR/bpIqNJ5ianF.nRht2l/HRhr6zmCp9vYUvvsqynflf9e");
    QTest::newRow("2a 8-bit a3 ab") << QByteArray("\xa3"
                                                  "ab")
                                    << QStringLiteral("$2a$05$/OK.fbVrR/bpIqNJ5ianF.6IflQkJytoRVc1yuaNtHfiuq.FRlSIS");
    QTest::newRow("2y 8-bit a3 ab") << QByteArray("\xa3"
                                                  "ab")
                                    << QStringLiteral("$2y$05$/OK.fbVrR/bpIqNJ5ianF.6IflQkJytoRVc1yuaNtHfiuq.FRlSIS");
    QTest::newRow("2a 8-bit aa over 72") << QByteArray("\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa"
                                                       "\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa"
                                                       "\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa"
                                                       "\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa"
                                                       "\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa"
                                                       "\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa\xaa"
                                                       "chars after 72 are ignored as usual")
                                         << QStringLiteral(
                                                "$2a$05$/OK.fbVrR/bpIqNJ5ianF.swQOIzjOiJ9GHEPuhEkvqrUyvWhEMx6");
    QTest::newRow("2a 8-bit aa 55") << QByteArray("\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55"
                                                  "\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55"
                                                  "\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55"
                                                  "\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55"
                                                  "\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55"
                                                  "\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55\xaa\x55")
                                    << QStringLiteral("$2a$05$/OK.fbVrR/bpIqNJ5ianF.R9xrDjiycxMbQE2bp.vgqlYpW5wx2yy");
    QTest::newRow("2a 8-bit 55 aa ff") << QByteArray("\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff"
                                                     "\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff"
                                                     "\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff"
                                                     "\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff"
                                                     "\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff"
                                                     "\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff\x55\xaa\xff")
                                       << QStringLiteral(
                                              "$2a$05$/OK.fbVrR/bpIqNJ5ianF.9tQZzcJfm3uj2NvJ/n5xkhpqLrMpWCe");
}

void SageBcryptTest::matchesOpenwallVector()
{
    QFETCH(QByteArray, password);
    QFETCH(QString, expected);

    QString hash;
    QString error;
    QVERIFY2(SageBcrypt::hash(password, expected.left(29), hash, error), qPrintable(error));
    QCOMPARE(hash, expected);
}

void SageBcryptTest::rejectsBadSetting_data()
{
    QTest::addColumn<QString>("setting");

    QTest::newRow("not a setting") << QStringLiteral("not-a-salt");
    QTest::newRow("cost below 4") << QStringLiteral("$2a$03$CCCCCCCCCCCCCCCCCCCCC.");
    QTest::newRow("cost above 12") << QStringLiteral("$2a$13$CCCCCCCCCCCCCCCCCCCCC.");
    QTest::newRow("2x prefix") << QStringLiteral("$2x$05$CCCCCCCCCCCCCCCCCCCCC.");
    QTest::newRow("2c prefix") << QStringLiteral("$2c$05$CCCCCCCCCCCCCCCCCCCCC.");
    QTest::newRow("md5 prefix") << QStringLiteral("$1$05$CCCCCCCCCCCCCCCCCCCCCC.");
    QTest::newRow("no dollar after cost") << QStringLiteral("$2a$05XCCCCCCCCCCCCCCCCCCCCC.");
    QTest::newRow("one digit cost") << QStringLiteral("$2a$5$CCCCCCCCCCCCCCCCCCCCCC.");
    QTest::newRow("bad salt character") << QStringLiteral("$2a$05$CCCCCCCCCC*CCCCCCCCCC.");
}

void SageBcryptTest::rejectsBadSetting()
{
    QFETCH(QString, setting);

    QString hash;
    QString error;
    QVERIFY(!SageBcrypt::hash("U*U", setting, hash, error));
    QVERIFY(!error.isEmpty());
}

QTEST_APPLESS_MAIN(SageBcryptTest)
#include "SageBcryptTest.moc"
