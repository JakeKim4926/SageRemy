#pragma once

#include "core/dashboard/ISageMallConnectionChecker.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>

class SageMallRequestLimiter;

enum class SageCafe24Field
{
    MallId,
    ClientId,
    ClientSecret,
    RedirectUri,
    AuthorizationCode
};

class SageCafe24ConnectionChecker : public ISageMallConnectionChecker
{
public:
    SageCafe24ConnectionChecker(const QString& probeDirectory, SageMallRequestLimiter& requestLimiter);

    SageMall mall() const override;
    QString title() const override;
    QList<SageMallConnectionField> fields() const override;
    bool hasAuthorizationStep() const override;
    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override;
    bool check(const QStringList& values, const std::function<bool()>& isCanceled, SageMallProbeFileDto& outProbeFile,
               QString& outError) const override;

    static QString authorizationCode(const QString& pastedText);
    static bool apiUrl(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError);

private:
    QString m_probeDirectory{};
    SageMallRequestLimiter& m_requestLimiter;
};
