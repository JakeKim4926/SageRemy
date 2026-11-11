#pragma once

#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QList>
#include <QString>

#include <functional>
#include <utility>

class QNetworkRequest;

struct SageMallHttpReply
{
    int m_status = SAGE_HTTP_STATUS_NONE;
    QByteArray m_body{};
    QString m_networkError{};
    QList<std::pair<QByteArray, QByteArray>> m_rateLimitHeaders{};
    bool m_isCanceled = false;
};

class SageMallHttp
{
public:
    static SageMallHttpReply get(const QNetworkRequest& request, const std::function<bool()>& isCanceled);
    static SageMallHttpReply postForm(const QNetworkRequest& request, const QByteArray& body,
                                      const std::function<bool()>& isCanceled);
    static bool waitForInterval(int intervalMs, const std::function<bool()>& isCanceled);
    static QString failureMessage(const SageMallHttpReply& reply);
    static bool readAccessToken(const SageMallHttpReply& reply, QString& outAccessToken, QString& outError);
    static QByteArray formBody(const QList<std::pair<QString, QString>>& fields);
    static QList<std::pair<QByteArray, QByteArray>>
    rateLimitHeaders(const QList<std::pair<QByteArray, QByteArray>>& rawHeaders);
};
