#include "infra/db/SageDbQuery.h"

#include "infra/db/SageDbDefine.h"

#include <QSqlError>

bool SageDbQuery::prepare(QSqlQuery& query, const QString& sql, SageDbErrorDto& outError)
{
    if (!query.prepare(sql)) {
        outError = dbError(SAGE_DB_ERROR_EXECUTE, SAGE_DB_ERROR_SQL_DETAIL_FORMAT.arg(query.lastError().text()));
        return false;
    }
    return true;
}

bool SageDbQuery::prepare(QSqlQuery& query, const QString& sql, QString& outError)
{
    SageDbErrorDto error;
    if (!prepare(query, sql, error)) {
        outError = dbErrorLine(error);
        return false;
    }
    return true;
}

bool SageDbQuery::execute(QSqlQuery& query, SageDbErrorDto& outError)
{
    if (!query.exec()) {
        outError = dbError(SAGE_DB_ERROR_EXECUTE, SAGE_DB_ERROR_SQL_DETAIL_FORMAT.arg(query.lastError().text()));
        return false;
    }
    return true;
}

bool SageDbQuery::execute(QSqlQuery& query, QString& outError)
{
    SageDbErrorDto error;
    if (!execute(query, error)) {
        outError = dbErrorLine(error);
        return false;
    }
    return true;
}
