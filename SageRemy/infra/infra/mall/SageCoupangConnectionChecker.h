#pragma once

#include "core/dashboard/ISageMallConnectionChecker.h"

#include <QByteArray>
#include <QDate>
#include <QJsonValue>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>
#include <utility>

class QNetworkRequest;
class SageMallRequestLimiter;
class SageMallSettingsRepository;

enum class SageCoupangField
{
    VendorId,
    AccessKey,
    SecretKey
};

struct SageCoupangCredentials
{
    QString m_vendorId{};
    QString m_accessKey{};
    QString m_secretKey{};
};

struct SageCoupangSignedRequestParts
{
    QUrl m_url{};
    QList<std::pair<QByteArray, QByteArray>> m_headers{};
};

class SageCoupangConnectionChecker : public ISageMallConnectionChecker
{
public:
    SageCoupangConnectionChecker(const QString& host, const QString& probeDirectory,
                                 SageMallRequestLimiter& requestLimiter,
                                 SageMallRequestLimiter& rocketGrowthRequestLimiter,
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

    static QString ordersPath(const QString& vendorId);
    static QString rocketGrowthOrdersPath(const QString& vendorId);
    static QString ordersQuery(const QDate& createdDate);
    static QString signedMessage(const QString& signedDate, const QString& path, const QString& query);
    static QByteArray authorization(const QString& accessKey, const QString& secretKey, const QString& signedDate,
                                    const QString& path, const QString& query);
    static SageCoupangSignedRequestParts signedRequestParts(const QString& host,
                                                            const SageCoupangCredentials& credentials,
                                                            const QString& path, const QString& query);
    static QNetworkRequest signedRequest(const QString& host, const SageCoupangCredentials& credentials,
                                         const QString& path, const QString& query);
    static QNetworkRequest rocketGrowthRequest(const QString& host, const SageCoupangCredentials& credentials,
                                               const QString& path, const QString& query);
    static bool isSuccessResponseCode(const QJsonValue& code);
    static bool readOrdersResponse(const QByteArray& body, QString& outError);

private:
    QString m_host{};
    QString m_probeDirectory{};
    SageMallRequestLimiter& m_requestLimiter;
    SageMallRequestLimiter& m_rocketGrowthRequestLimiter;
    const SageMallSettingsRepository& m_settingsRepository;
};
