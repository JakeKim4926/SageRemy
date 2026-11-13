#pragma once

#include <QSqlQuery>
#include <QString>

class SageDbQuery
{
public:
    static bool prepare(QSqlQuery& query, const QString& sql, QString& outError);
    static bool execute(QSqlQuery& query, QString& outError);
};
