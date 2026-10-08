#include "infra/mall/SageMallSettingsRepository.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>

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

QString SageMallSettingsRepository::sectionName(SageMall mall)
{
    switch (mall) {
    case SageMall::Naver:
        return SAGE_MALL_SECTION_NAVER;
    case SageMall::Coupang:
        return SAGE_MALL_SECTION_COUPANG;
    case SageMall::Cafe24:
        return SAGE_MALL_SECTION_CAFE24;
    case SageMall::Kurly:
        return SAGE_MALL_SECTION_KURLY;
    }
    return QString();
}

QString SageMallSettingsRepository::filePath() const
{
    return m_filePath;
}

bool SageMallSettingsRepository::isLinked(SageMall mall) const
{
    return demoState(mall) != SageMallDemoState::Unlinked;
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
    settings.beginGroup(sectionName(mall));
    settings.setValue(SAGE_MALL_KEY_LAST_SUCCESS, successTime.toString(Qt::ISODate));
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

QString SageMallSettingsRepository::readValue(SageMall mall, const QString& key) const
{
    QSettings settings(m_filePath, QSettings::IniFormat);
    settings.beginGroup(sectionName(mall));
    return settings.value(key).toString();
}
