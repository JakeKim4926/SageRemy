#include "infra/db/SageSchemaInitializer.h"

#include "infra/db/SageDbConnection.h"
#include "infra/db/SageDbDefine.h"
#include "infra/db/SageDbQuery.h"

#include <QSqlQuery>
#include <QVariant>

namespace {

const QString SAGE_DB_SQL_CREATE_SAGE_USER = QStringLiteral("CREATE TABLE IF NOT EXISTS SageUser ("
                                                            "    user_id   INTEGER PRIMARY KEY AUTOINCREMENT,"
                                                            "    login_id  TEXT NOT NULL UNIQUE,"
                                                            "    pw_hash   TEXT NOT NULL,"
                                                            "    role      INTEGER NOT NULL DEFAULT 0,"
                                                            "    must_change_pw INTEGER NOT NULL DEFAULT 0,"
                                                            "    CHECK (role >= 0),"
                                                            "    CHECK (must_change_pw IN (0, 1))"
                                                            ");");
const QString SAGE_DB_SQL_CREATE_SAGE_MALL_SALES_HOUR = QStringLiteral("CREATE TABLE IF NOT EXISTS SageMallSalesHour ("
                                                                       "    mall                    TEXT NOT NULL,"
                                                                       "    sales_date              TEXT NOT NULL,"
                                                                       "    sales_hour              INTEGER NOT NULL,"
                                                                       "    paid_product_amount     REAL NOT NULL,"
                                                                       "    refunded_product_amount REAL NOT NULL,"
                                                                       "    shipping_fee            REAL NOT NULL,"
                                                                       "    product_orders          REAL NOT NULL,"
                                                                       "    refunded_product_orders REAL NOT NULL,"
                                                                       "    visitors                REAL,"
                                                                       "    PRIMARY KEY (mall, sales_date, sales_hour),"
                                                                       "    CHECK (sales_hour BETWEEN 0 AND 23)"
                                                                       ");");
const QString SAGE_DB_SQL_SELECT_SCHEMA_VERSION = QStringLiteral("PRAGMA user_version;");
const QString SAGE_DB_SQL_SET_SCHEMA_VERSION = QStringLiteral("PRAGMA user_version = %1;");

constexpr int SAGE_DB_SCHEMA_VERSION_COLUMN = 0;

bool readSchemaVersion(const SageDbConnection& connection, int& outVersion, QString& outError)
{
    outVersion = SAGE_DB_SCHEMA_VERSION_NONE;
    QSqlQuery query(connection.database());
    if (!SageDbQuery::prepare(query, SAGE_DB_SQL_SELECT_SCHEMA_VERSION, outError) ||
        !SageDbQuery::execute(query, outError)) {
        return false;
    }
    if (query.next()) {
        outVersion = query.value(SAGE_DB_SCHEMA_VERSION_COLUMN).toInt();
    }
    return true;
}

}

SageSchemaInitializer::SageSchemaInitializer(const SageDbConfig& config)
    : m_config(config)
{
}

bool SageSchemaInitializer::prepare(QString& outError) const
{
    SageDbConnection connection(m_config);
    if (!connection.open(outError)) {
        return false;
    }
    int schemaVersion = SAGE_DB_SCHEMA_VERSION_NONE;
    if (!readSchemaVersion(connection, schemaVersion, outError)) {
        return false;
    }
    if (schemaVersion > SAGE_DB_SCHEMA_VERSION) {
        outError = SAGE_DB_ERROR_NEWER_SCHEMA.arg(m_config.m_databasePath, QString::number(schemaVersion),
                                                  QString::number(SAGE_DB_SCHEMA_VERSION));
        return false;
    }
    if (!connection.execute(SAGE_DB_SQL_CREATE_SAGE_USER, outError) ||
        !connection.execute(SAGE_DB_SQL_CREATE_SAGE_MALL_SALES_HOUR, outError)) {
        return false;
    }
    if (schemaVersion == SAGE_DB_SCHEMA_VERSION) {
        return true;
    }
    return connection.execute(SAGE_DB_SQL_SET_SCHEMA_VERSION.arg(SAGE_DB_SCHEMA_VERSION), outError);
}
