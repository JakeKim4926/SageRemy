#pragma once

#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/ISageMallSettingsRepository.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "infra/mall/SageMallDefine.h"

#include <QDateTime>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <optional>

class SageMallSettingsRepository : public ISageMallSettingsRepository
{
public:
    explicit SageMallSettingsRepository(const QString& filePath);

    static bool buildDefaultFilePath(QString& outFilePath, QString& outError);

    bool writeExampleFileIfMissing(QString& outError) const;

    QString filePath() const override;
    bool isLinked(SageMall mall) const override;
    std::optional<QDateTime> lastSuccess(SageMall mall) const override;
    bool saveLastSuccess(SageMall mall, const QDateTime& successTime, QString& outError) const override;
    SageSalesBasis salesBasis() const override;
    bool saveSalesBasis(const SageSalesBasis& basis, QString& outError) const override;
    SageCafe24OrderPlaces cafe24OrderPlaces() const override;
    bool saveCafe24OrderPlaces(const SageCafe24OrderPlaces& places, SageMallFetchErrorDto& outError) const override;

    SageMallDemoState demoState(SageMall mall) const;
    bool hasRequiredCredentials(SageMall mall) const;
    std::optional<QString> credential(SageMall mall, const QString& key) const;
    bool saveCredentials(SageMall mall, const QMap<QString, QString>& credentials,
                         SageMallFetchErrorDto& outError) const;
    bool saveCheckedConnection(SageMall mall, const QMap<QString, QString>& credentials,
                               SageMallFetchErrorDto& outError) const;
    SageMallSavedConnectionDto savedConnection(SageMall mall, const QList<SageMallConnectionField>& fields) const;
    QStringList connectionValues(SageMall mall, const QList<SageMallConnectionField>& fields,
                                 const QStringList& enteredValues) const;
    bool saveRejectedRefreshToken(SageMall mall, const QString& refreshToken, SageMallFetchErrorDto& outError) const;
    bool isRefreshTokenRejected(SageMall mall, const QString& refreshToken) const;
    bool readCafe24OrderPlaces(SageCafe24OrderPlaces& outPlaces, SageMallFetchErrorDto& outError) const;

    static bool readFlag(const QVariant& value, bool defaultFlag, bool& outFlag);

private:
    QString readValue(SageMall mall, const QString& key) const;
    static QStringList connectionFieldKeys(SageMall mall, const QList<SageMallConnectionField>& fields);
    static QString refreshTokenHash(const QString& refreshToken);
    bool readSectionFlag(const QString& section, const QString& key, bool defaultFlag, bool& outFlag,
                         SageMallFetchErrorDto& outError) const;
    bool writeValues(const QString& section, const QMap<QString, QVariant>& values,
                     SageMallFetchErrorDto& outError) const;
    bool writeValues(const QString& section, const QMap<QString, QVariant>& values, QString& outError) const;

private:
    QString m_filePath{};
};
