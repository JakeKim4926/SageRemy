#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QMutex>
#include <QString>
#include <QStringList>

#include <utility>

struct SageMallDataCheckNoteDto
{
    QString m_subject{};
    QString m_message{};
    QString m_values{};
};

inline QString mallDataCheckValues(const QList<std::pair<QString, QString>>& keyValues)
{
    QStringList texts;
    for (const std::pair<QString, QString>& keyValue : keyValues) {
        texts.append(SAGE_MALL_DATA_CHECK_VALUE_FORMAT.arg(keyValue.first, keyValue.second));
    }
    return texts.join(SAGE_MALL_DATA_CHECK_VALUE_SEPARATOR);
}

inline SageMallDataCheckNoteDto mallDataCheckNote(const QString& message, const QString& values)
{
    SageMallDataCheckNoteDto note;
    note.m_message = message;
    note.m_values = values;
    return note;
}

inline void setMallDataCheckSubject(QList<SageMallDataCheckNoteDto>& notes, qsizetype firstIndex,
                                    const QString& subject)
{
    for (qsizetype index = firstIndex; index < notes.size(); ++index) {
        if (notes[index].m_subject.isEmpty()) {
            notes[index].m_subject = subject;
        }
    }
}

class SageMallDataCheckLog
{
public:
    explicit SageMallDataCheckLog(const QString& directory);

    static bool buildDefaultDirectory(QString& outDirectory, QString& outError);
    static QString line(const QDateTime& checkedAt, SageMall mall, const SageMallDataCheckNoteDto& note);

    QString filePath() const;
    QString rotatedFilePath() const;
    void append(SageMall mall, const QList<SageMallDataCheckNoteDto>& notes) const;

private:
    bool write(const QByteArray& content, QString& outError) const;

private:
    QString m_directory{};
    mutable QMutex m_mutex{};
};
