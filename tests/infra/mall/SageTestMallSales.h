#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/mall/SageMallDataCheckLog.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallErrorDetail.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QIODevice>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QTime>

#include <functional>

namespace SageTestMallSales {

inline QString causeThenDetail(const SageMallFetchErrorDto& error)
{
    static thread_local const QRegularExpression detailTagPattern(QStringLiteral("[A-Za-z]+="));
    if (error.m_cause.contains(detailTagPattern)) {
        return QStringLiteral("detail tag in cause: ") + error.m_cause;
    }
    return mallErrorLine(error);
}

inline std::function<bool()> notCanceled()
{
    return []() { return false; };
}

inline QDateTime kstDateTime(const QDate& date, const QTime& time)
{
    return QDateTime(date, time, kstTimeZone());
}

inline QDateTime testUntil()
{
    return kstDateTime(QDate(2026, 10, 20), QTime(14, 32, 5));
}

inline QDateTime pastUntil()
{
    return kstDateTime(QDate(2026, 10, 25), QTime(9, 0));
}

inline QJsonObject withValue(const QJsonObject& object, const QString& key, const QJsonValue& value)
{
    QJsonObject changed = object;
    changed.insert(key, value);
    return changed;
}

inline QList<SageSalesDayDto> requestedDays(const QDate& firstDate, const QDate& lastDate)
{
    QList<SageSalesDayDto> days;
    for (QDate date = firstDate; date <= lastDate; date = date.addDays(1)) {
        SageSalesDayDto day;
        day.m_date = date;
        day.m_hourBins = QList<SageSalesBinDto>(24);
        day.m_isVisitorsProvided = false;
        days.append(day);
    }
    return days;
}

inline QStringList dataCheckNoteTexts(const QList<SageMallDataCheckNoteDto>& notes)
{
    QStringList texts;
    for (const SageMallDataCheckNoteDto& note : notes) {
        texts.append(note.m_subject + QStringLiteral(" | ") + note.m_message + QStringLiteral(" | ") + note.m_values);
    }
    return texts;
}

inline QStringList dataCheckLogLinesWithoutTime(const SageMallDataCheckLog& log)
{
    QFile file(log.filePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return QStringList();
    }
    QStringList lines;
    const QStringList fileLines = QString::fromUtf8(file.readAll()).split(QStringLiteral("\n"), Qt::SkipEmptyParts);
    for (const QString& line : fileLines) {
        lines.append(line.section(QStringLiteral(" | "), 1));
    }
    return lines;
}

}
