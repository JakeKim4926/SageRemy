#pragma once

#include "core/dashboard/ISageMallConnectionChecker.h"

#include <QByteArray>
#include <QDate>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>
#include <utility>

class QNetworkRequest;
class SageMallRequestLimiter;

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
    SageCoupangConnectionChecker(const QString& probeDirectory, SageMallRequestLimiter& requestLimiter);

    SageMall mall() const override;
    QString title() const override;
    QList<SageMallConnectionField> fields() const override;
    bool hasAuthorizationStep() const override;
    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override;
    bool check(const QStringList& values, const std::function<bool()>& isCanceled, SageMallProbeFileDto& outProbeFile,
               QString& outError) const override;

    static QString ordersPath(const QString& vendorId);
    static QString ordersQuery(const QDate& createdDate);
    static QString signedMessage(const QString& signedDate, const QString& path, const QString& query);
    static QByteArray authorization(const QString& accessKey, const QString& secretKey, const QString& signedDate,
                                    const QString& path, const QString& query);
    static SageCoupangSignedRequestParts signedRequestParts(const SageCoupangCredentials& credentials,
                                                            const QString& path, const QString& query);
    static QNetworkRequest signedRequest(const SageCoupangCredentials& credentials, const QString& path,
                                         const QString& query);

private:
    QString m_probeDirectory{};
    SageMallRequestLimiter& m_requestLimiter;
};
