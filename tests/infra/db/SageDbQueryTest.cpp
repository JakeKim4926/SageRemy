#include "infra/db/SageDbQuery.h"

#include "infra/db/SageDbConfig.h"
#include "infra/db/SageDbConnection.h"
#include "infra/db/SageDbErrorDto.h"

#include <QObject>
#include <QSqlQuery>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QVariant>

class SageDbQueryTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void prepareAcceptsValidSql();
    void prepareFailsOnInvalidSql();
    void executeStoresRow();
    void executeFailsOnConstraintViolation();
    void failureKeepsCauseAndDetailApart();

private:
    QTemporaryDir m_temporaryDirectory{};
    SageDbConfig m_config{};
};

void SageDbQueryTest::init()
{
    QVERIFY(m_temporaryDirectory.isValid());
    m_config.m_databasePath =
        m_temporaryDirectory.filePath(QStringLiteral("%1.db").arg(QString::fromLatin1(QTest::currentTestFunction())));
    SageDbConnection connection(m_config);
    QString error;
    QVERIFY2(connection.open(error), qPrintable(error));
    QVERIFY2(connection.execute(
                 QStringLiteral("CREATE TABLE item (id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE);"), error),
             qPrintable(error));
}

void SageDbQueryTest::prepareAcceptsValidSql()
{
    SageDbConnection connection(m_config);
    QString error;
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());

    QVERIFY2(SageDbQuery::prepare(query, QStringLiteral("SELECT COUNT(*) FROM item WHERE name = ?;"), error),
             qPrintable(error));

    QVERIFY(error.isEmpty());
}

void SageDbQueryTest::prepareFailsOnInvalidSql()
{
    SageDbConnection connection(m_config);
    QString error;
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());

    QCOMPARE(SageDbQuery::prepare(query, QStringLiteral("SELEC name FROM item;"), error), false);

    QVERIFY(error.startsWith(QStringLiteral("SQLite SQL 실행 실패.")));
}

void SageDbQueryTest::executeStoresRow()
{
    SageDbConnection connection(m_config);
    QString error;
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());
    QVERIFY2(SageDbQuery::prepare(query, QStringLiteral("INSERT INTO item (name) VALUES (?);"), error),
             qPrintable(error));
    query.addBindValue(QStringLiteral("first"));

    QVERIFY2(SageDbQuery::execute(query, error), qPrintable(error));

    QSqlQuery rowQuery(connection.database());
    QVERIFY(rowQuery.exec(QStringLiteral("SELECT name FROM item;")));
    QVERIFY(rowQuery.next());
    QCOMPARE(rowQuery.value(0).toString(), QStringLiteral("first"));
    QVERIFY(!rowQuery.next());
}

void SageDbQueryTest::executeFailsOnConstraintViolation()
{
    SageDbConnection connection(m_config);
    QString error;
    QVERIFY2(connection.open(error), qPrintable(error));
    QSqlQuery query(connection.database());
    QVERIFY2(SageDbQuery::prepare(query, QStringLiteral("INSERT INTO item (name) VALUES (?);"), error),
             qPrintable(error));
    query.addBindValue(QStringLiteral("same"));
    QVERIFY2(SageDbQuery::execute(query, error), qPrintable(error));
    query.addBindValue(QStringLiteral("same"));

    QCOMPARE(SageDbQuery::execute(query, error), false);

    QVERIFY(error.startsWith(QStringLiteral("SQLite SQL 실행 실패.")));
}

void SageDbQueryTest::failureKeepsCauseAndDetailApart()
{
    SageDbConnection connection(m_config);
    QString openError;
    QVERIFY2(connection.open(openError), qPrintable(openError));
    QSqlQuery query(connection.database());
    SageDbErrorDto error;
    QString errorText;

    QCOMPARE(SageDbQuery::prepare(query, QStringLiteral("SELEC name FROM item;"), error), false);
    QCOMPARE(SageDbQuery::prepare(query, QStringLiteral("SELEC name FROM item;"), errorText), false);

    QCOMPARE(error.m_cause, QStringLiteral("SQLite SQL 실행 실패."));
    QVERIFY(error.m_detail.startsWith(QStringLiteral("Error=")));
    QCOMPARE(errorText, error.m_cause + QStringLiteral(" ") + error.m_detail);
}

QTEST_GUILESS_MAIN(SageDbQueryTest)

#include "SageDbQueryTest.moc"
