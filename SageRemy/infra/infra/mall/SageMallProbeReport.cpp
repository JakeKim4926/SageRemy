#include "infra/mall/SageMallProbeReport.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"

#include <QByteArray>
#include <QDir>
#include <QJsonArray>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimeZone>
#include <QVariant>

#include <utility>

SageMallProbeReport::SageMallProbeReport(SageMall mall, const QDateTime& measuredAt, const QString& appVersion)
    : m_mall(mall)
    , m_measuredAt(measuredAt)
{
    const QTimeZone measuredOffset = QTimeZone::fromSecondsAheadOfUtc(measuredAt.offsetFromUtc());
    addLine(SAGE_MALL_PROBE_LABEL_MALL, mallSectionName(mall));
    addLine(SAGE_MALL_PROBE_LABEL_MEASURED_AT, measuredAt.toTimeZone(measuredOffset).toString(Qt::ISODate));
    addLine(SAGE_MALL_PROBE_LABEL_APP_VERSION, appVersion.isEmpty() ? SAGE_MALL_PROBE_NONE : appVersion);
}

bool SageMallProbeReport::buildDefaultDirectory(QString& outDirectory, QString& outError)
{
    const QString desktopDirectory = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    if (desktopDirectory.isEmpty()) {
        outError = SAGE_MALL_ERROR_PROBE_DIRECTORY_NOT_FOUND;
        return false;
    }

    outDirectory = desktopDirectory;
    return true;
}

QStringList SageMallProbeReport::lines() const
{
    return m_lines;
}

QString SageMallProbeReport::fileName() const
{
    return SAGE_MALL_PROBE_FILE_NAME_FORMAT.arg(mallSectionName(m_mall),
                                                m_measuredAt.toString(SAGE_MALL_PROBE_FILE_TIME_FORMAT));
}

void SageMallProbeReport::addLine(const QString& label, const QString& value)
{
    m_lines.append(SAGE_MALL_PROBE_LINE_FORMAT.arg(label, value));
}

void SageMallProbeReport::addReply(const QString& label, const SageMallHttpReply& reply, const QString& summary)
{
    const QString status = QString::number(reply.m_status);
    if (reply.m_rateLimitHoldRemainingMs.has_value()) {
        addLine(label, SageMallHttp::failureMessage(reply));
    } else if (reply.m_status == SAGE_HTTP_STATUS_NONE) {
        addLine(label, SAGE_MALL_PROBE_NETWORK_FORMAT.arg(reply.m_networkError));
    } else if (isSuccess(reply.m_status)) {
        addLine(label, SAGE_MALL_PROBE_SUCCESS_FORMAT.arg(status, summary));
    } else {
        const QString errorPreview =
            QString::fromUtf8(reply.m_body).left(SAGE_MALL_CONNECTION_BODY_PREVIEW).simplified();
        addLine(label, SAGE_MALL_PROBE_FAILURE_FORMAT.arg(status, errorPreview));
    }
    for (const std::pair<QByteArray, QByteArray>& header : reply.m_rateLimitHeaders) {
        addLine(SAGE_MALL_PROBE_HEADER_LABEL_FORMAT.arg(label, QString::fromLatin1(header.first)),
                QString::fromLatin1(header.second));
    }
}

void SageMallProbeReport::addFieldNames(const QString& label, const QJsonValue& value)
{
    const QStringList paths = fieldPaths(value);
    addLine(label, paths.isEmpty() ? SAGE_MALL_PROBE_NONE : paths.join(SAGE_MALL_PROBE_LIST_SEPARATOR));
}

bool SageMallProbeReport::save(const QString& directory, QString& outFileName, QString& outError) const
{
    const QString name = fileName();
    const QString filePath = QDir(directory).filePath(name);
    const QByteArray content = (m_lines.join(SAGE_MALL_PROBE_LINE_BREAK) + SAGE_MALL_PROBE_LINE_BREAK).toUtf8();
    if (directory.isEmpty()) {
        outError = SAGE_UI_MALL_CONNECT_PROBE_NO_DESKTOP;
        return false;
    }
    QSaveFile probeFile(filePath);
    if (!QDir().mkpath(directory) || !probeFile.open(QIODevice::WriteOnly) ||
        probeFile.write(content) != content.size() || !probeFile.commit()) {
        outError =
            SAGE_UI_MALL_CONNECT_PROBE_WRITE_FAILED.arg(QDir::toNativeSeparators(filePath), probeFile.errorString());
        return false;
    }
    outFileName = name;
    return true;
}

bool SageMallProbeReport::isSuccess(int status)
{
    return status >= SAGE_HTTP_SUCCESS_FIRST && status < SAGE_HTTP_SUCCESS_END;
}

QStringList SageMallProbeReport::fieldPaths(const QJsonValue& value)
{
    QStringList paths;
    appendFieldPaths(value, QString(), paths);
    return paths;
}

QString SageMallProbeReport::valueText(const QJsonValue& value)
{
    if (value.isUndefined() || value.isNull()) {
        return SAGE_MALL_PROBE_NONE;
    }
    if (value.isArray()) {
        return value.toVariant().toStringList().join(SAGE_MALL_PROBE_LIST_SEPARATOR);
    }
    return value.toVariant().toString();
}

QString SageMallProbeReport::flagText(bool isSet)
{
    return isSet ? SAGE_MALL_PROBE_TRUE : SAGE_MALL_PROBE_FALSE;
}

void SageMallProbeReport::appendFieldPaths(const QJsonValue& value, const QString& path, QStringList& outPaths)
{
    if (value.isObject()) {
        const QJsonObject object = value.toObject();
        if (object.isEmpty() && !path.isEmpty()) {
            outPaths.append(path);
            return;
        }
        const QStringList keys = object.keys();
        for (const QString& key : keys) {
            const QString childPath = path.isEmpty() ? key : path + SAGE_MALL_PROBE_FIELD_PATH_SEPARATOR + key;
            appendFieldPaths(object.value(key), childPath, outPaths);
        }
        return;
    }
    if (value.isArray()) {
        const QJsonArray array = value.toArray();
        const QString arrayPath = path + SAGE_MALL_PROBE_ARRAY_SUFFIX;
        if (!array.isEmpty() && (array.first().isObject() || array.first().isArray())) {
            appendFieldPaths(array.first(), arrayPath, outPaths);
            return;
        }
        outPaths.append(arrayPath);
        return;
    }
    if (!value.isUndefined() && !path.isEmpty()) {
        outPaths.append(path);
    }
}
