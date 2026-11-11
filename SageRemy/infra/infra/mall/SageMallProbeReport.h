#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QDateTime>
#include <QJsonValue>
#include <QString>
#include <QStringList>

struct SageMallHttpReply;

class SageMallProbeReport
{
public:
    SageMallProbeReport(SageMall mall, const QDateTime& measuredAt, const QString& appVersion);

    static bool buildDefaultDirectory(QString& outDirectory, QString& outError);

    QStringList lines() const;
    QString fileName() const;

    void addLine(const QString& label, const QString& value);
    void addReply(const QString& label, const SageMallHttpReply& reply, const QString& summary);
    void addFieldNames(const QString& label, const QJsonValue& value);
    bool save(const QString& directory, QString& outFileName, QString& outError) const;

    static bool isSuccess(int status);
    static QStringList fieldPaths(const QJsonValue& value);
    static QString valueText(const QJsonValue& value);
    static QString flagText(bool isSet);

private:
    static void appendFieldPaths(const QJsonValue& value, const QString& path, QStringList& outPaths);

private:
    SageMall m_mall = SageMall::Naver;
    QDateTime m_measuredAt{};
    QStringList m_lines{};
};
