#pragma once

#include <QByteArray>
#include <QString>

class SageBcrypt
{
public:
    static bool hash(const QByteArray& password, const QString& setting, QString& outHash, QString& outError);
};
