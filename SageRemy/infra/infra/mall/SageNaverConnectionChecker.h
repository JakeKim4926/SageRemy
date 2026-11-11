#pragma once

#include "core/dashboard/ISageMallConnectionChecker.h"

#include <QByteArray>
#include <QDate>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>

class SageMallRequestLimiter;

enum class SageNaverField
{
    ClientId,
    ClientSecret
};

class SageNaverConnectionChecker : public ISageMallConnectionChecker
{
public:
    SageNaverConnectionChecker(const QString& probeDirectory, SageMallRequestLimiter& requestLimiter);

    SageMall mall() const override;
    QString title() const override;
    QList<SageMallConnectionField> fields() const override;
    bool hasAuthorizationStep() const override;
    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override;
    bool check(const QStringList& values, const std::function<bool()>& isCanceled, SageMallProbeFileDto& outProbeFile,
               QString& outError) const override;

    static QString ordersQuery(const QDate& payDate);
    static bool buildTokenRequestBody(const QString& clientId, const QString& clientSecret, QByteArray& outBody,
                                      QString& outError);
    static bool clientSecretSign(const QString& clientId, const QString& clientSecret, const QString& timestamp,
                                 QByteArray& outSign, QString& outError);

private:
    QString m_probeDirectory{};
    SageMallRequestLimiter& m_requestLimiter;
};
