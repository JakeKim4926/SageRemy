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
class SageMallSettingsRepository;
struct SageMallFetchErrorDto;

enum class SageNaverField
{
    ClientId,
    ClientSecret
};

class SageNaverConnectionChecker : public ISageMallConnectionChecker
{
public:
    SageNaverConnectionChecker(const QString& host, const QString& probeDirectory,
                               SageMallRequestLimiter& requestLimiter,
                               const SageMallSettingsRepository& settingsRepository);

    SageMall mall() const override;
    QString title() const override;
    QList<SageMallConnectionField> fields() const override;
    bool hasAuthorizationStep() const override;
    SageMallSavedConnectionDto savedConnection() const override;
    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override;
    bool check(const QStringList& enteredValues, const std::function<bool()>& isCanceled,
               SageMallProbeFileDto& outProbeFile, SageMallCredentialsSaveDto& outCredentialsSave,
               QString& outError) const override;

    bool saveCredentials(const QStringList& values, QString& outError) const;

    static QString ordersQuery(const QDate& payDate);
    static bool buildTokenRequestBody(const QString& clientId, const QString& clientSecret, QByteArray& outBody,
                                      QString& outError);
    static bool requestAccessToken(const QString& host, const QString& clientId, const QString& clientSecret,
                                   SageMallRequestLimiter& requestLimiter, const std::function<bool()>& isCanceled,
                                   QByteArray& outTokenBody, QString& outAccessToken, SageMallFetchErrorDto& outError);
    static bool clientSecretSign(const QString& clientId, const QString& clientSecret, const QString& timestamp,
                                 QByteArray& outSign, QString& outError);

private:
    QString m_host{};
    QString m_probeDirectory{};
    SageMallRequestLimiter& m_requestLimiter;
    const SageMallSettingsRepository& m_settingsRepository;
};
