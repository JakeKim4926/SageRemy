#include "infra/db/SageSchemaInitializer.h"

#include "infra/db/SageDbConfig.h"
#include "infra/db/SageDbConnection.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QSqlQuery>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>

class SageSchemaInitializerTest : public QObject
{
    Q_OBJECT

private slots:
    void prepareCreatesMissingFoldersAndTable();
    void prepareCanRunTwice();
    void prepareCreatesSageUserColumnsInOrder();
    void prepareCreatesSageMallSalesHourColumnsInOrder();
    void prepareKeysSageMallSalesHourByMallDateAndHour();
    void prepareMarksSchemaVersionOne();
    void prepareUpgradesDatabaseWithOnlySageUser();
    void prepareRejectsHigherSchemaVersionWithoutChanging();
    void prepareFailsWhenFolderPathIsAFile();
};

void SageSchemaInitializerTest::prepareCreatesMissingFoldersAndTable()
{
    const QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("nested/deeper/test.db"));
    const SageSchemaInitializer initializer(config);
    QString error;

    QVERIFY2(initializer.prepare(error), qPrintable(error));

    QVERIFY(QFileInfo::exists(config.m_databasePath));
    SageDbConnection connection(config);
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());
    QVERIFY(query.exec(QStringLiteral("SELECT name FROM sqlite_master WHERE type = 'table' AND name = 'SageUser';")));
    QVERIFY(query.next());
}

void SageSchemaInitializerTest::prepareCanRunTwice()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    const SageSchemaInitializer initializer(config);
    QString error;

    QVERIFY2(initializer.prepare(error), qPrintable(error));
    QVERIFY2(initializer.prepare(error), qPrintable(error));
}

void SageSchemaInitializerTest::prepareCreatesSageUserColumnsInOrder()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    QString error;
    QVERIFY2(SageSchemaInitializer(config).prepare(error), qPrintable(error));

    SageDbConnection connection(config);
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());
    QVERIFY(query.exec(QStringLiteral("PRAGMA table_info(SageUser);")));
    QStringList columns;
    while (query.next()) {
        columns.append(query.value(1).toString());
    }

    const QStringList expected = {QStringLiteral("user_id"), QStringLiteral("login_id"), QStringLiteral("pw_hash"),
                                  QStringLiteral("role"), QStringLiteral("must_change_pw")};
    QCOMPARE(columns, expected);
}

void SageSchemaInitializerTest::prepareCreatesSageMallSalesHourColumnsInOrder()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    QString error;
    QVERIFY2(SageSchemaInitializer(config).prepare(error), qPrintable(error));

    SageDbConnection connection(config);
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());
    QVERIFY(query.exec(QStringLiteral("PRAGMA table_info(SageMallSalesHour);")));
    QStringList columns;
    QStringList nullableColumns;
    while (query.next()) {
        columns.append(query.value(1).toString());
        if (query.value(3).toInt() == 0) {
            nullableColumns.append(query.value(1).toString());
        }
    }

    const QStringList expected = {QStringLiteral("mall"),
                                  QStringLiteral("sales_date"),
                                  QStringLiteral("sales_hour"),
                                  QStringLiteral("paid_product_amount"),
                                  QStringLiteral("refunded_product_amount"),
                                  QStringLiteral("shipping_fee"),
                                  QStringLiteral("product_orders"),
                                  QStringLiteral("refunded_product_orders"),
                                  QStringLiteral("visitors")};
    QCOMPARE(columns, expected);
    QCOMPARE(nullableColumns, QStringList{QStringLiteral("visitors")});
}

void SageSchemaInitializerTest::prepareKeysSageMallSalesHourByMallDateAndHour()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    QString error;
    QVERIFY2(SageSchemaInitializer(config).prepare(error), qPrintable(error));

    SageDbConnection connection(config);
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());
    QVERIFY(query.exec(QStringLiteral("PRAGMA table_info(SageMallSalesHour);")));
    QStringList keyColumns = {QString(), QString(), QString()};
    while (query.next()) {
        const int keyOrder = query.value(5).toInt();
        if (keyOrder > 0) {
            keyColumns[keyOrder - 1] = query.value(1).toString();
        }
    }

    const QStringList expected = {QStringLiteral("mall"), QStringLiteral("sales_date"), QStringLiteral("sales_hour")};
    QCOMPARE(keyColumns, expected);
}

void SageSchemaInitializerTest::prepareMarksSchemaVersionOne()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    QString error;
    QVERIFY2(SageSchemaInitializer(config).prepare(error), qPrintable(error));

    SageDbConnection connection(config);
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());
    QVERIFY(query.exec(QStringLiteral("PRAGMA user_version;")));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toInt(), 1);
}

void SageSchemaInitializerTest::prepareUpgradesDatabaseWithOnlySageUser()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    QString error;
    {
        SageDbConnection connection(config);
        QVERIFY2(connection.open(error), qPrintable(error));
        QSqlQuery query(connection.database());
        QVERIFY(
            query.exec(QStringLiteral("CREATE TABLE SageUser (user_id INTEGER PRIMARY KEY AUTOINCREMENT, "
                                      "login_id TEXT NOT NULL UNIQUE, pw_hash TEXT NOT NULL, "
                                      "role INTEGER NOT NULL DEFAULT 0, must_change_pw INTEGER NOT NULL DEFAULT 0);")));
        QVERIFY(query.exec(QStringLiteral("INSERT INTO SageUser (login_id, pw_hash) VALUES ('admin', 'hash');")));
    }

    QVERIFY2(SageSchemaInitializer(config).prepare(error), qPrintable(error));

    SageDbConnection connection(config);
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());
    QVERIFY(query.exec(QStringLiteral("SELECT COUNT(*) FROM SageUser;")));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toInt(), 1);
    QVERIFY(query.exec(QStringLiteral("SELECT COUNT(*) FROM SageMallSalesHour;")));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toInt(), 0);
    QVERIFY(query.exec(QStringLiteral("PRAGMA user_version;")));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toInt(), 1);
}

void SageSchemaInitializerTest::prepareRejectsHigherSchemaVersionWithoutChanging()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    QString error;
    {
        SageDbConnection connection(config);
        QVERIFY2(connection.open(error), qPrintable(error));
        QVERIFY2(connection.execute(QStringLiteral("PRAGMA user_version = 2;"), error), qPrintable(error));
    }

    QVERIFY(!SageSchemaInitializer(config).prepare(error));

    QCOMPARE(error, QStringLiteral(
                        "매출 기록 파일을 더 새 버전의 SageRemy가 만들었습니다. 새 버전을 설치한 뒤 다시 실행하세요. "
                        "DBPath=%1, SchemaVersion=2, AppSchemaVersion=1")
                        .arg(config.m_databasePath));
    SageDbConnection connection(config);
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());
    QVERIFY(query.exec(QStringLiteral("PRAGMA user_version;")));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toInt(), 2);
    QVERIFY(connection.database().tables().isEmpty());
}

void SageSchemaInitializerTest::prepareFailsWhenFolderPathIsAFile()
{
    const QTemporaryDir temporaryDirectory;
    const QString blockerPath = temporaryDirectory.filePath(QStringLiteral("blocker"));
    QFile blocker(blockerPath);
    QVERIFY(blocker.open(QIODevice::WriteOnly));
    blocker.close();
    SageDbConfig config;
    config.m_databasePath = QDir(blockerPath).filePath(QStringLiteral("test.db"));
    QString error;

    QCOMPARE(SageSchemaInitializer(config).prepare(error), false);

    QVERIFY(error.contains(QStringLiteral("동일한 이름의 파일이 존재하여 폴더를 만들 수 없습니다.")));
}

QTEST_GUILESS_MAIN(SageSchemaInitializerTest)

#include "SageSchemaInitializerTest.moc"
