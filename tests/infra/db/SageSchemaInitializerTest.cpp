#include "infra/db/SageSchemaInitializer.h"

#include "infra/db/SageDbConfig.h"
#include "infra/db/SageDbConnection.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFuture>
#include <QObject>
#include <QSemaphore>
#include <QSqlQuery>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>
#include <QtConcurrentRun>

namespace {

const QString SAGE_TEST_CREATE_SALES_HOUR_VERSION_ONE =
    QStringLiteral("CREATE TABLE SageMallSalesHour (mall TEXT NOT NULL, sales_date TEXT NOT NULL, "
                   "sales_hour INTEGER NOT NULL, paid_product_amount REAL NOT NULL, "
                   "refunded_product_amount REAL NOT NULL, shipping_fee REAL NOT NULL, product_orders REAL NOT NULL, "
                   "refunded_product_orders REAL NOT NULL, visitors REAL, PRIMARY KEY (mall, sales_date, sales_hour), "
                   "CHECK (sales_hour BETWEEN 0 AND 23));");

bool writeSalesOfThreeMalls(const SageDbConfig& config, int schemaVersion, QString& outError)
{
    SageDbConnection connection(config);
    if (!connection.open(outError) || !connection.execute(SAGE_TEST_CREATE_SALES_HOUR_VERSION_ONE, outError)) {
        return false;
    }
    const QStringList malls = {QStringLiteral("naver"), QStringLiteral("coupang"), QStringLiteral("cafe24")};
    for (const QString& mall : malls) {
        for (int hour = 0; hour < 2; ++hour) {
            const QString insert = QStringLiteral("INSERT INTO SageMallSalesHour VALUES "
                                                  "('%1', '2026-11-10', %2, 1000, 0, 0, 1, 0, NULL);")
                                       .arg(mall)
                                       .arg(hour);
            if (!connection.execute(insert, outError)) {
                return false;
            }
        }
    }
    return connection.execute(QStringLiteral("PRAGMA user_version = %1;").arg(schemaVersion), outError);
}

QStringList storedMallHours(const SageDbConfig& config)
{
    QString error;
    SageDbConnection connection(config);
    if (!connection.open(error)) {
        return {error};
    }
    QSqlQuery query(connection.database());
    if (!query.exec(QStringLiteral("SELECT mall, sales_hour FROM SageMallSalesHour ORDER BY mall, sales_hour;"))) {
        return {QStringLiteral("query failed")};
    }
    QStringList mallHours;
    while (query.next()) {
        mallHours.append(QStringLiteral("%1/%2").arg(query.value(0).toString(), query.value(1).toString()));
    }
    return mallHours;
}

QString markVersionTwoWhileHoldingWriteLock(const SageDbConfig& config, QSemaphore& writeLockHeld)
{
    QString error;
    SageDbConnection connection(config);
    const bool isWriteLockHeld = connection.open(error) &&
                                 connection.execute(QStringLiteral("BEGIN IMMEDIATE;"), error) &&
                                 connection.execute(QStringLiteral("PRAGMA user_version = 2;"), error);
    writeLockHeld.release();
    if (!isWriteLockHeld) {
        return error;
    }
    QThread::msleep(1000);
    connection.execute(QStringLiteral("COMMIT;"), error);
    return error;
}

int schemaVersionOf(const SageDbConfig& config)
{
    QString error;
    SageDbConnection connection(config);
    if (!connection.open(error)) {
        return -1;
    }
    QSqlQuery query(connection.database());
    if (!query.exec(QStringLiteral("PRAGMA user_version;")) || !query.next()) {
        return -1;
    }
    return query.value(0).toInt();
}

}

class SageSchemaInitializerTest : public QObject
{
    Q_OBJECT

private slots:
    void prepareCreatesMissingFoldersAndTable();
    void prepareCanRunTwice();
    void prepareCreatesSageUserColumnsInOrder();
    void prepareCreatesSageMallSalesHourColumnsInOrder();
    void prepareKeysSageMallSalesHourByMallDateAndHour();
    void prepareMarksSchemaVersionTwo();
    void prepareUpgradesDatabaseWithOnlySageUser();
    void prepareDeletesCoupangAndCafe24SalesOfVersionOne();
    void prepareKeepsSalesOfVersionTwo();
    void prepareKeepsVersionOneAndSalesWhenDeleteFails();
    void prepareKeepsSalesWhenOtherStartMarkedVersionTwoFirst();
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

void SageSchemaInitializerTest::prepareMarksSchemaVersionTwo()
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
    QCOMPARE(query.value(0).toInt(), 2);
    QVERIFY(query.exec(QStringLiteral("SELECT COUNT(*) FROM SageMallSalesHour;")));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toInt(), 0);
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
    QCOMPARE(query.value(0).toInt(), 2);
}

void SageSchemaInitializerTest::prepareDeletesCoupangAndCafe24SalesOfVersionOne()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    QString error;
    QVERIFY2(writeSalesOfThreeMalls(config, 1, error), qPrintable(error));

    QVERIFY2(SageSchemaInitializer(config).prepare(error), qPrintable(error));

    QCOMPARE(storedMallHours(config), QStringList({QStringLiteral("naver/0"), QStringLiteral("naver/1")}));
    QCOMPARE(schemaVersionOf(config), 2);
}

void SageSchemaInitializerTest::prepareKeepsSalesOfVersionTwo()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    QString error;
    QVERIFY2(writeSalesOfThreeMalls(config, 2, error), qPrintable(error));

    QVERIFY2(SageSchemaInitializer(config).prepare(error), qPrintable(error));

    QCOMPARE(storedMallHours(config),
             QStringList({QStringLiteral("cafe24/0"), QStringLiteral("cafe24/1"), QStringLiteral("coupang/0"),
                          QStringLiteral("coupang/1"), QStringLiteral("naver/0"), QStringLiteral("naver/1")}));
    QCOMPARE(schemaVersionOf(config), 2);
}

void SageSchemaInitializerTest::prepareKeepsVersionOneAndSalesWhenDeleteFails()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    QString error;
    QVERIFY2(writeSalesOfThreeMalls(config, 1, error), qPrintable(error));
    {
        SageDbConnection connection(config);
        QVERIFY2(connection.open(error), qPrintable(error));
        QVERIFY2(connection.execute(QStringLiteral("CREATE TRIGGER block_cafe24_delete BEFORE DELETE ON "
                                                   "SageMallSalesHour WHEN OLD.mall = 'cafe24' "
                                                   "BEGIN SELECT RAISE(ABORT, 'cafe24 delete blocked'); END;"),
                                    error),
                 qPrintable(error));
    }

    QVERIFY(!SageSchemaInitializer(config).prepare(error));

    QVERIFY2(error.contains(QStringLiteral("cafe24 delete blocked")), qPrintable(error));
    QCOMPARE(storedMallHours(config),
             QStringList({QStringLiteral("cafe24/0"), QStringLiteral("cafe24/1"), QStringLiteral("coupang/0"),
                          QStringLiteral("coupang/1"), QStringLiteral("naver/0"), QStringLiteral("naver/1")}));
    QCOMPARE(schemaVersionOf(config), 1);
}

void SageSchemaInitializerTest::prepareKeepsSalesWhenOtherStartMarkedVersionTwoFirst()
{
    const QTemporaryDir temporaryDirectory;
    SageDbConfig config;
    config.m_databasePath = temporaryDirectory.filePath(QStringLiteral("test.db"));
    QString error;
    QVERIFY2(writeSalesOfThreeMalls(config, 1, error), qPrintable(error));
    QSemaphore writeLockHeld;
    const QFuture<QString> otherStart = QtConcurrent::run(
        [config, &writeLockHeld]() { return markVersionTwoWhileHoldingWriteLock(config, writeLockHeld); });
    writeLockHeld.acquire();

    const bool isPrepared = SageSchemaInitializer(config).prepare(error);
    const QString otherStartError = otherStart.result();

    QVERIFY2(isPrepared, qPrintable(error));
    QVERIFY2(otherStartError.isEmpty(), qPrintable(otherStartError));
    QCOMPARE(storedMallHours(config),
             QStringList({QStringLiteral("cafe24/0"), QStringLiteral("cafe24/1"), QStringLiteral("coupang/0"),
                          QStringLiteral("coupang/1"), QStringLiteral("naver/0"), QStringLiteral("naver/1")}));
    QCOMPARE(schemaVersionOf(config), 2);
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
        QVERIFY2(connection.execute(QStringLiteral("PRAGMA user_version = 3;"), error), qPrintable(error));
    }

    QVERIFY(!SageSchemaInitializer(config).prepare(error));

    QCOMPARE(error, QStringLiteral(
                        "매출 기록 파일을 더 새 버전의 SageRemy가 만들었습니다. 새 버전을 설치한 뒤 다시 실행하세요. "
                        "DBPath=%1, SchemaVersion=3, AppSchemaVersion=2")
                        .arg(config.m_databasePath));
    SageDbConnection connection(config);
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());
    QVERIFY(query.exec(QStringLiteral("PRAGMA user_version;")));
    QVERIFY(query.next());
    QCOMPARE(query.value(0).toInt(), 3);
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

    QCOMPARE(error, QStringLiteral("동일한 이름의 파일이 존재하여 폴더를 만들 수 없습니다. Path=%1")
                        .arg(QFileInfo(config.m_databasePath).absolutePath()));
}

QTEST_GUILESS_MAIN(SageSchemaInitializerTest)

#include "SageSchemaInitializerTest.moc"
