#pragma once

#include "core/dashboard/ISageMallConnectionChecker.h"

#include <QByteArray>
#include <QDate>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

enum class SageCoupangField
{
    VendorId,
    AccessKey,
    SecretKey
};

class SageCoupangConnectionChecker : public ISageMallConnectionChecker
{
public:
    SageMall mall() const override;
    QString title() const override;
    QList<SageMallConnectionField> fields() const override;
    bool hasAuthorizationStep() const override;
    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override;
    bool check(const QStringList& values, QString& outError) const override;

    static QString ordersPath(const QString& vendorId);
    static QString ordersQuery(const QDate& createdDate);
    static QString signedMessage(const QString& signedDate, const QString& path, const QString& query);
    static QByteArray authorization(const QString& accessKey, const QString& secretKey, const QString& signedDate,
                                    const QString& path, const QString& query);
};
