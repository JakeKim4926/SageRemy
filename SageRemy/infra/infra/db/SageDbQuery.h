#pragma once

#include "infra/db/SageDbErrorDto.h"

#include <QSqlQuery>
#include <QString>

class SageDbQuery
{
public:
    static bool prepare(QSqlQuery& query, const QString& sql, SageDbErrorDto& outError);
    static bool prepare(QSqlQuery& query, const QString& sql, QString& outError);
    static bool execute(QSqlQuery& query, SageDbErrorDto& outError);
    static bool execute(QSqlQuery& query, QString& outError);
};
