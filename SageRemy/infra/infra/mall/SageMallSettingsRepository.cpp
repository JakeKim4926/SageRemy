#include "infra/mall/SageMallSettingsRepository.h"

#include "SageDefine.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "infra/mall/SageMallErrorDetail.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QList>
#include <QMap>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QTimeZone>
#include <QVariant>

#include <optional>

namespace {

QDateTime kstDateTimeFromText(const QString& text, Qt::DateFormat format)
{
    const QDateTime utcWallClock = QDateTime::fromString(text + SAGE_MALL_ISO_UTC_DESIGNATOR, format);
    if (utcWallClock.isValid()) {
        return QDateTime(utcWallClock.date(), utcWallClock.time(), kstTimeZone());
    }
    return QDateTime::fromString(text, format);
}

}

SageMallSettingsRepository::SageMallSettingsRepository(const QString& filePath)
    : m_filePath(filePath)
{
}

bool SageMallSettingsRepository::buildDefaultFilePath(QString& outFilePath, QString& outError)
{
    const QString dataDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataDirectory.isEmpty()) {
        outError = SAGE_MALL_ERROR_DIRECTORY_NOT_FOUND.arg(SAGE_MALL_SETTINGS_FILE_NAME);
        return false;
    }

    outFilePath = QDir(dataDirectory).filePath(SAGE_MALL_SETTINGS_FILE_NAME);
    return true;
}

bool SageMallSettingsRepository::writeExampleFileIfMissing(QString& outError) const
{
    const QFileInfo fileInfo(m_filePath);
    if (fileInfo.exists()) {
        return true;
    }

    QFile exampleFile(SAGE_MALL_SETTINGS_EXAMPLE_RESOURCE);
    if (!exampleFile.open(QIODevice::ReadOnly)) {
        outError = SAGE_MALL_ERROR_EXAMPLE_READ.arg(SAGE_MALL_SETTINGS_EXAMPLE_RESOURCE);
        return false;
    }
    const QByteArray exampleContent = exampleFile.readAll();

    QSaveFile settingsFile(m_filePath);
    if (!QDir().mkpath(fileInfo.absolutePath()) || !settingsFile.open(QIODevice::WriteOnly) ||
        settingsFile.write(exampleContent) != exampleContent.size() || !settingsFile.commit()) {
        outError = SAGE_MALL_ERROR_CREATE.arg(m_filePath);
        return false;
    }
    return true;
}

QString SageMallSettingsRepository::filePath() const
{
    return m_filePath;
}

bool SageMallSettingsRepository::isLinked(SageMall mall) const
{
    return demoState(mall) != SageMallDemoState::Unlinked || hasRequiredCredentials(mall);
}

std::optional<QDateTime> SageMallSettingsRepository::lastSuccess(SageMall mall) const
{
    const QDateTime successTime = kstDateTimeFromText(readValue(mall, SAGE_MALL_KEY_LAST_SUCCESS), Qt::ISODate);
    if (!successTime.isValid()) {
        return std::nullopt;
    }
    return successTime;
}

bool SageMallSettingsRepository::saveLastSuccess(SageMall mall, const QDateTime& successTime, QString& outError) const
{
    return writeValues(mallSectionName(mall),
                       {{SAGE_MALL_KEY_LAST_SUCCESS, successTime.toTimeZone(kstTimeZone()).toString(Qt::ISODate)}},
                       outError);
}

SageSalesBasis SageMallSettingsRepository::salesBasis() const
{
    const SageSalesBasis defaultBasis{};
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(SAGE_SALES_BASIS_SECTION);
    SageSalesBasis basis;
    basis.m_isRefundDeducted =
        settings.value(SAGE_SALES_BASIS_KEY_REFUND_DEDUCTED, defaultBasis.m_isRefundDeducted).toBool();
    basis.m_isShippingFeeIncluded =
        settings.value(SAGE_SALES_BASIS_KEY_SHIPPING_FEE_INCLUDED, defaultBasis.m_isShippingFeeIncluded).toBool();
    return basis;
}

bool SageMallSettingsRepository::saveSalesBasis(const SageSalesBasis& basis, QString& outError) const
{
    return writeValues(SAGE_SALES_BASIS_SECTION,
                       {{SAGE_SALES_BASIS_KEY_REFUND_DEDUCTED, basis.m_isRefundDeducted},
                        {SAGE_SALES_BASIS_KEY_SHIPPING_FEE_INCLUDED, basis.m_isShippingFeeIncluded}},
                       outError);
}

SageCafe24OrderPlaces SageMallSettingsRepository::cafe24OrderPlaces() const
{
    SageCafe24OrderPlaces places;
    SageMallFetchErrorDto error;
    if (!readCafe24OrderPlaces(places, error)) {
        return SageCafe24OrderPlaces{};
    }
    return places;
}

bool SageMallSettingsRepository::readCafe24OrderPlaces(SageCafe24OrderPlaces& outPlaces,
                                                       SageMallFetchErrorDto& outError) const
{
    const SageCafe24OrderPlaces defaultPlaces{};
    SageCafe24OrderPlaces places;
    if (!readSectionFlag(SAGE_CAFE24_ORDER_PLACES_SECTION, SAGE_CAFE24_ORDER_PLACES_KEY_SMARTSTORE_INCLUDED,
                         defaultPlaces.m_isSmartstoreIncluded, places.m_isSmartstoreIncluded, outError) ||
        !readSectionFlag(SAGE_CAFE24_ORDER_PLACES_SECTION, SAGE_CAFE24_ORDER_PLACES_KEY_COUPANG_INCLUDED,
                         defaultPlaces.m_isCoupangIncluded, places.m_isCoupangIncluded, outError) ||
        !readSectionFlag(SAGE_CAFE24_ORDER_PLACES_SECTION, SAGE_CAFE24_ORDER_PLACES_KEY_OTHER_MARKET_INCLUDED,
                         defaultPlaces.m_isOtherMarketIncluded, places.m_isOtherMarketIncluded, outError)) {
        return false;
    }
    outPlaces = places;
    return true;
}

bool SageMallSettingsRepository::readSectionFlag(const QString& section, const QString& key, bool defaultFlag,
                                                 bool& outFlag, SageMallFetchErrorDto& outError) const
{
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(section);
    const QVariant value = settings.value(key);
    if (!readFlag(value, defaultFlag, outFlag)) {
        outError = mallAppError(
            SAGE_MALL_ERROR_FLAG_VALUE.arg(
                (SAGE_MALL_FLAG_TRUE_TEXTS + SAGE_MALL_FLAG_FALSE_TEXTS).join(SAGE_MALL_FLAG_TEXT_SEPARATOR)),
            SAGE_MALL_ERROR_SECTION_KEY_VALUE_DETAIL_FORMAT.arg(section, key, value.toString()));
        return false;
    }
    return true;
}

bool SageMallSettingsRepository::readFlag(const QVariant& value, bool defaultFlag, bool& outFlag)
{
    if (!value.isValid()) {
        outFlag = defaultFlag;
        return true;
    }
    const QString text = value.toString().toLower();
    if (SAGE_MALL_FLAG_TRUE_TEXTS.contains(text)) {
        outFlag = true;
        return true;
    }
    if (SAGE_MALL_FLAG_FALSE_TEXTS.contains(text)) {
        outFlag = false;
        return true;
    }
    return false;
}

bool SageMallSettingsRepository::saveCafe24OrderPlaces(const SageCafe24OrderPlaces& places,
                                                       SageMallFetchErrorDto& outError) const
{
    return writeValues(SAGE_CAFE24_ORDER_PLACES_SECTION,
                       {{SAGE_CAFE24_ORDER_PLACES_KEY_SMARTSTORE_INCLUDED, places.m_isSmartstoreIncluded},
                        {SAGE_CAFE24_ORDER_PLACES_KEY_COUPANG_INCLUDED, places.m_isCoupangIncluded},
                        {SAGE_CAFE24_ORDER_PLACES_KEY_OTHER_MARKET_INCLUDED, places.m_isOtherMarketIncluded}},
                       outError);
}

SageMallDemoState SageMallSettingsRepository::demoState(SageMall mall) const
{
    const QString stateText = readValue(mall, SAGE_MALL_KEY_DEMO_STATE);
    if (stateText == SAGE_MALL_DEMO_STATE_NORMAL) {
        return SageMallDemoState::Normal;
    }
    if (stateText == SAGE_MALL_DEMO_STATE_LOADING) {
        return SageMallDemoState::Loading;
    }
    if (stateText == SAGE_MALL_DEMO_STATE_ERROR) {
        return SageMallDemoState::Error;
    }
    return SageMallDemoState::Unlinked;
}

bool SageMallSettingsRepository::hasRequiredCredentials(SageMall mall) const
{
    const QStringList requiredKeys = SAGE_MALL_REQUIRED_CREDENTIAL_KEYS.value(mall);
    if (requiredKeys.isEmpty()) {
        return false;
    }
    for (const QString& key : requiredKeys) {
        if (!credential(mall, key).has_value()) {
            return false;
        }
    }
    return true;
}

std::optional<QString> SageMallSettingsRepository::credential(SageMall mall, const QString& key) const
{
    const QString value = readValue(mall, key);
    if (value.isEmpty()) {
        return std::nullopt;
    }
    return value;
}

bool SageMallSettingsRepository::saveCredentials(SageMall mall, const QMap<QString, QString>& credentials,
                                                 SageMallFetchErrorDto& outError) const
{
    QMap<QString, QVariant> values;
    for (QMap<QString, QString>::const_iterator entry = credentials.cbegin(); entry != credentials.cend(); ++entry) {
        values.insert(entry.key(), entry.value());
    }
    return writeValues(mallSectionName(mall), values, outError);
}

bool SageMallSettingsRepository::saveCheckedConnection(SageMall mall, const QMap<QString, QString>& credentials,
                                                       SageMallFetchErrorDto& outError) const
{
    QMap<QString, QString> checkedCredentials = credentials;
    checkedCredentials.insert(SAGE_MALL_KEY_CONNECTION_CHECKED_AT, currentKstDateTime().toString(Qt::ISODate));
    return saveCredentials(mall, checkedCredentials, outError);
}

SageMallSavedConnectionDto
SageMallSettingsRepository::savedConnection(SageMall mall, const QList<SageMallConnectionField>& fields) const
{
    SageMallSavedConnectionDto saved;
    const QStringList fieldKeys = connectionFieldKeys(mall, fields);
    for (int index = SAGE_FIRST_INDEX; index < fields.size(); ++index) {
        SageMallSavedFieldDto savedField;
        const std::optional<QString> value =
            fieldKeys.at(index).isEmpty() ? std::nullopt : credential(mall, fieldKeys.at(index));
        savedField.m_isSaved = value.has_value();
        const bool isSecret =
            fields.at(index).m_isSecret || SAGE_MALL_SECRET_CREDENTIAL_KEYS.contains(fieldKeys.at(index));
        if (value.has_value() && !isSecret) {
            savedField.m_value = value.value();
        }
        saved.m_fields.append(savedField);
    }

    const QDateTime checkedAt = kstDateTimeFromText(readValue(mall, SAGE_MALL_KEY_CONNECTION_CHECKED_AT), Qt::ISODate);
    if (checkedAt.isValid()) {
        saved.m_checkedAt = checkedAt;
    }

    const std::optional<QString> refreshToken = credential(mall, SAGE_MALL_KEY_REFRESH_TOKEN);
    if (!refreshToken.has_value()) {
        return saved;
    }
    const bool isRefreshTokenRejected = this->isRefreshTokenRejected(mall, refreshToken.value());
    saved.m_authorizationState =
        isRefreshTokenRejected ? SageMallAuthorizationState::Expired : SageMallAuthorizationState::Valid;
    const QDateTime expiresAt =
        kstDateTimeFromText(readValue(mall, SAGE_MALL_KEY_REFRESH_TOKEN_EXPIRES_AT), Qt::ISODateWithMs);
    if (!expiresAt.isValid()) {
        return saved;
    }
    const bool hasExpiryPassed = expiresAt <= currentKstDateTime();
    if (isRefreshTokenRejected && !hasExpiryPassed) {
        return saved;
    }
    saved.m_authorizationExpiresAt = expiresAt;
    if (hasExpiryPassed) {
        saved.m_authorizationState = SageMallAuthorizationState::Expired;
    }
    return saved;
}

QStringList SageMallSettingsRepository::connectionValues(SageMall mall, const QList<SageMallConnectionField>& fields,
                                                         const QStringList& enteredValues) const
{
    QStringList values = enteredValues;
    const QStringList fieldKeys = connectionFieldKeys(mall, fields);
    for (int index = SAGE_FIRST_INDEX; index < fields.size() && index < values.size(); ++index) {
        if (fields.at(index).m_isSecret && values.at(index).isEmpty() && !fieldKeys.at(index).isEmpty()) {
            values[index] = credential(mall, fieldKeys.at(index)).value_or(QString());
        }
    }
    return values;
}

bool SageMallSettingsRepository::saveRejectedRefreshToken(SageMall mall, const QString& refreshToken,
                                                          SageMallFetchErrorDto& outError) const
{
    return writeValues(mallSectionName(mall),
                       {{SAGE_MALL_KEY_REJECTED_REFRESH_TOKEN_SHA256, refreshTokenHash(refreshToken)}}, outError);
}

bool SageMallSettingsRepository::isRefreshTokenRejected(SageMall mall, const QString& refreshToken) const
{
    return readValue(mall, SAGE_MALL_KEY_REJECTED_REFRESH_TOKEN_SHA256) == refreshTokenHash(refreshToken);
}

QString SageMallSettingsRepository::refreshTokenHash(const QString& refreshToken)
{
    return QString::fromLatin1(QCryptographicHash::hash(refreshToken.toUtf8(), QCryptographicHash::Sha256).toHex());
}

QStringList SageMallSettingsRepository::connectionFieldKeys(SageMall mall, const QList<SageMallConnectionField>& fields)
{
    const QStringList savedKeys = SAGE_MALL_CONNECTION_FIELD_KEYS.value(mall);
    QStringList fieldKeys;
    int savedKeyIndex = SAGE_FIRST_INDEX;
    for (const SageMallConnectionField& field : fields) {
        if (field.m_isAuthorizationCode || savedKeyIndex >= savedKeys.size()) {
            fieldKeys.append(QString());
            continue;
        }
        fieldKeys.append(savedKeys.at(savedKeyIndex++));
    }
    return fieldKeys;
}

bool SageMallSettingsRepository::writeValues(const QString& section, const QMap<QString, QVariant>& values,
                                             QString& outError) const
{
    SageMallFetchErrorDto error;
    if (!writeValues(section, values, error)) {
        outError = mallErrorLine(error);
        return false;
    }
    return true;
}

bool SageMallSettingsRepository::writeValues(const QString& section, const QMap<QString, QVariant>& values,
                                             SageMallFetchErrorDto& outError) const
{
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(section);
    QMap<QString, QVariant> previousValues;
    for (QMap<QString, QVariant>::const_iterator entry = values.cbegin(); entry != values.cend(); ++entry) {
        previousValues.insert(entry.key(), settings.value(entry.key()));
        settings.setValue(entry.key(), entry.value());
    }
    settings.endGroup();
    settings.sync();
    if (settings.status() == QSettings::NoError) {
        return true;
    }

    settings.beginGroup(section);
    for (QMap<QString, QVariant>::const_iterator entry = previousValues.cbegin(); entry != previousValues.cend();
         ++entry) {
        if (entry.value().isValid()) {
            settings.setValue(entry.key(), entry.value());
        } else {
            settings.remove(entry.key());
        }
    }
    settings.endGroup();
    settings.sync();
    outError = mallAppError(SAGE_MALL_ERROR_SAVE, SAGE_MALL_ERROR_FILE_DETAIL_FORMAT.arg(m_filePath));
    return false;
}

QString SageMallSettingsRepository::readValue(SageMall mall, const QString& key) const
{
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(mallSectionName(mall));
    return settings.value(key).toString();
}
