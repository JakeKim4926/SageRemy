#include "infra/db/SageDbQuery.h"

#include "infra/db/SageDbDefine.h"

#include <QSqlError>

bool SageDbQuery::prepare(QSqlQuery& query, const QString& sql, QString& outError)
{
    if (!query.prepare(sql)) {
        outError = SAGE_DB_ERROR_EXECUTE.arg(query.lastError().text());
        return false;
    }
    return true;
}

bool SageDbQuery::execute(QSqlQuery& query, QString& outError)
{
    if (!query.exec()) {
        outError = SAGE_DB_ERROR_EXECUTE.arg(query.lastError().text());
        return false;
    }
    return true;
}
