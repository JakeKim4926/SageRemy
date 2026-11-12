#include "infra/mall/SageMallSettingsRepository.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBasis.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QVariant>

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
    const QDateTime successTime = QDateTime::fromString(readValue(mall, SAGE_MALL_KEY_LAST_SUCCESS), Qt::ISODate);
    if (!successTime.isValid()) {
        return std::nullopt;
    }
    return successTime;
}

bool SageMallSettingsRepository::saveLastSuccess(SageMall mall, const QDateTime& successTime, QString& outError) const
{
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(mallSectionName(mall));
    settings.setValue(SAGE_MALL_KEY_LAST_SUCCESS, successTime.toString(Qt::ISODate));
    settings.endGroup();
    settings.sync();

    if (settings.status() != QSettings::NoError) {
        outError = SAGE_MALL_ERROR_SAVE.arg(m_filePath);
        return false;
    }
    return true;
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
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(SAGE_SALES_BASIS_SECTION);
    settings.setValue(SAGE_SALES_BASIS_KEY_REFUND_DEDUCTED, basis.m_isRefundDeducted);
    settings.setValue(SAGE_SALES_BASIS_KEY_SHIPPING_FEE_INCLUDED, basis.m_isShippingFeeIncluded);
    settings.endGroup();
    settings.sync();

    if (settings.status() != QSettings::NoError) {
        outError = SAGE_MALL_ERROR_SAVE.arg(m_filePath);
        return false;
    }
    return true;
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
                                                 QString& outError) const
{
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(mallSectionName(mall));
    for (QMap<QString, QString>::const_iterator entry = credentials.cbegin(); entry != credentials.cend(); ++entry) {
        settings.setValue(entry.key(), entry.value());
    }
    settings.endGroup();
    settings.sync();

    if (settings.status() != QSettings::NoError) {
        outError = SAGE_MALL_ERROR_SAVE.arg(m_filePath);
        return false;
    }
    return true;
}

QString SageMallSettingsRepository::readValue(SageMall mall, const QString& key) const
{
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(mallSectionName(mall));
    return settings.value(key).toString();
}
