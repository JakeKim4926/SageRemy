#pragma once

#include "core/dashboard/ISageMallConnectionChecker.h"

#include <QByteArray>
#include <QDate>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>

enum class SageNaverField
{
    ClientId,
    ClientSecret
};

class SageNaverConnectionChecker : public ISageMallConnectionChecker
{
public:
    explicit SageNaverConnectionChecker(const QString& probeDirectory);

    SageMall mall() const override;
    QString title() const override;
    QList<SageMallConnectionField> fields() const override;
    bool hasAuthorizationStep() const override;
    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override;
    bool check(const QStringList& values, const std::function<bool()>& isCanceled, SageMallProbeFileDto& outProbeFile,
               QString& outError) const override;

    static QString ordersQuery(const QDate& payDate);
    static bool clientSecretSign(const QString& clientId, const QString& clientSecret, const QString& timestamp,
                                 QByteArray& outSign, QString& outError);

private:
    QString m_probeDirectory{};
};
