#include "infra/mall/SageMallDataCheckLog.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/SageInfraLog.h"
#include "infra/mall/SageMallDefine.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QMutexLocker>
#include <QStandardPaths>

SageMallDataCheckLog::SageMallDataCheckLog(const QString& directory)
    : m_directory(directory)
{
}

bool SageMallDataCheckLog::buildDefaultDirectory(QString& outDirectory, QString& outError)
{
    const QString dataDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dataDirectory.isEmpty()) {
        outError = SAGE_MALL_ERROR_DATA_CHECK_DIRECTORY_NOT_FOUND;
        return false;
    }

    outDirectory = QDir(dataDirectory).filePath(SAGE_MALL_DATA_CHECK_DIRECTORY_NAME);
    return true;
}

QString SageMallDataCheckLog::line(const QDateTime& checkedAt, SageMall mall, const SageMallDataCheckNoteDto& note)
{
    return SAGE_MALL_DATA_CHECK_LINE_FORMAT.arg(
        checkedAt.toTimeZone(kstTimeZone()).toString(SAGE_MALL_DATA_CHECK_TIME_FORMAT), mallSectionName(mall).toUpper(),
        note.m_subject.isEmpty() ? SAGE_MALL_DATA_CHECK_NO_SUBJECT : note.m_subject, note.m_message, note.m_values);
}

QString SageMallDataCheckLog::filePath() const
{
    return QDir(m_directory).filePath(SAGE_MALL_DATA_CHECK_FILE_NAME);
}

QString SageMallDataCheckLog::rotatedFilePath() const
{
    return QDir(m_directory).filePath(SAGE_MALL_DATA_CHECK_ROTATED_FILE_NAME);
}

void SageMallDataCheckLog::append(SageMall mall, const QList<SageMallDataCheckNoteDto>& notes) const
{
    if (notes.isEmpty()) {
        return;
    }
    const QDateTime checkedAt = currentKstDateTime();
    QString content;
    for (const SageMallDataCheckNoteDto& note : notes) {
        content += line(checkedAt, mall, note) + SAGE_MALL_DATA_CHECK_LINE_BREAK;
    }
    QString error;
    const QMutexLocker locker(&m_mutex);
    if (!write(content.toUtf8(), error)) {
        qCWarning(sageInfraLog).noquote() << error;
    }
}

bool SageMallDataCheckLog::write(const QByteArray& content, QString& outError) const
{
    if (m_directory.isEmpty()) {
        outError = SAGE_MALL_ERROR_DATA_CHECK_DIRECTORY_NOT_FOUND;
        return false;
    }
    const QString path = filePath();
    if (!QDir().mkpath(m_directory)) {
        outError = SAGE_MALL_LOG_DATA_CHECK_WRITE_FAILED.arg(path, SAGE_MALL_ERROR_DATA_CHECK_CREATE_DIRECTORY);
        return false;
    }
    if (QFileInfo(path).size() > SAGE_MALL_DATA_CHECK_MAX_BYTES) {
        QFile::remove(rotatedFilePath());
        QFile fullFile(path);
        if (!fullFile.rename(rotatedFilePath())) {
            outError = SAGE_MALL_LOG_DATA_CHECK_WRITE_FAILED.arg(path, fullFile.errorString());
            return false;
        }
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append) || file.write(content) != content.size()) {
        outError = SAGE_MALL_LOG_DATA_CHECK_WRITE_FAILED.arg(path, file.errorString());
        return false;
    }
    return true;
}
