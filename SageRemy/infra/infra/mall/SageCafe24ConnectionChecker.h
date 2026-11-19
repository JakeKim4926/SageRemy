#pragma once

#include "core/dashboard/ISageMallConnectionChecker.h"

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>

class QNetworkRequest;
class SageCafe24AccessTokenSource;
class SageMallRequestLimiter;
class SageMallSettingsRepository;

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
    SageCafe24ConnectionChecker(const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl,
                                                         QString& outError)>& buildApiUrl,
                                const std::function<QUrl(const QString& path)>& buildAnalyticsApiUrl,
                                const QString& probeDirectory, SageMallRequestLimiter& requestLimiter,
                                const SageCafe24AccessTokenSource& accessTokenSource,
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

    bool saveCredentials(const QStringList& values, const QByteArray& tokenBody, QString& outError) const;

    static bool refreshTokenCredentials(const QByteArray& tokenBody, QMap<QString, QString>& outCredentials,
                                        QString& outError);
    static QNetworkRequest basicAuthorizedRequest(const QUrl& url, const QString& clientId,
                                                  const QString& clientSecret);
    static QString authorizationCode(const QString& pastedText);
    static bool apiUrl(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError);

private:
    bool issueAccessToken(const QStringList& values, const std::function<bool()>& isCanceled, QString& outAccessToken,
                          QByteArray& outTokenBody, QString& outError) const;
    bool savedAccessToken(const QStringList& values, const std::function<bool()>& isCanceled, QString& outAccessToken,
                          QString& outError) const;
    bool renewSavedAccessToken(const QString& rejectedAccessToken, const std::function<bool()>& isCanceled,
                               QString& outAccessToken, QString& outError) const;
    bool ordersCountRequest(const QString& mallId, const QString& accessToken, QNetworkRequest& outRequest,
                            QString& outError) const;
    bool saveRedirectUri(const QStringList& values, QString& outError) const;

private:
    std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)> m_buildApiUrl{};
    std::function<QUrl(const QString& path)> m_buildAnalyticsApiUrl{};
    QString m_probeDirectory{};
    SageMallRequestLimiter& m_requestLimiter;
    const SageCafe24AccessTokenSource& m_accessTokenSource;
    const SageMallSettingsRepository& m_settingsRepository;
};
