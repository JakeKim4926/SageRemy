#include "infra/mall/SageMallHttp.h"

#include "SageDefine.h"
#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QDeadlineTimer>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QObject>
#include <QRegularExpression>
#include <QString>
#include <QThread>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <functional>

namespace {

enum class SageMallHttpMethod
{
    Get,
    Post
};

SageMallHttpReply sendAndWait(const QNetworkRequest& request, SageMallHttpMethod method, const QByteArray& body,
                              const std::function<bool()>& isCanceled)
{
    SageMallHttpReply result;
    if (isCanceled()) {
        result.m_isCanceled = true;
        return result;
    }
    QNetworkAccessManager manager;
    QNetworkReply* reply = method == SageMallHttpMethod::Get ? manager.get(request) : manager.post(request, body);
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer cancelPollTimer;
    QObject::connect(&cancelPollTimer, &QTimer::timeout, reply, [reply, &isCanceled, &result]() {
        if (isCanceled()) {
            result.m_isCanceled = true;
            reply->abort();
        }
    });
    cancelPollTimer.start(SAGE_MALL_CANCEL_POLL_MS);
    loop.exec();
    result.m_status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    result.m_body = reply->readAll();
    result.m_networkError = reply->errorString();
    result.m_rateLimitHeaders = SageMallHttp::rateLimitHeaders(reply->rawHeaderPairs());
    return result;
}

}

SageMallHttpReply SageMallHttp::get(const QNetworkRequest& request, const std::function<bool()>& isCanceled)
{
    QNetworkRequest timedRequest(request);
    timedRequest.setTransferTimeout(SAGE_MALL_CONNECTION_TIMEOUT_MS);
    return sendAndWait(timedRequest, SageMallHttpMethod::Get, {}, isCanceled);
}

SageMallHttpReply SageMallHttp::postForm(const QNetworkRequest& request, const QByteArray& body,
                                         const std::function<bool()>& isCanceled)
{
    QNetworkRequest timedRequest(request);
    timedRequest.setTransferTimeout(SAGE_MALL_CONNECTION_TIMEOUT_MS);
    timedRequest.setHeader(QNetworkRequest::ContentTypeHeader, SAGE_MALL_FORM_CONTENT_TYPE);
    return sendAndWait(timedRequest, SageMallHttpMethod::Post, body, isCanceled);
}

bool SageMallHttp::waitForInterval(int intervalMs, const std::function<bool()>& isCanceled)
{
    const QDeadlineTimer deadline(intervalMs, Qt::PreciseTimer);
    while (!deadline.hasExpired()) {
        if (isCanceled()) {
            return false;
        }
        const qint64 sleepMs = std::min<qint64>(SAGE_MALL_CANCEL_POLL_MS, deadline.remainingTime());
        QThread::msleep(static_cast<unsigned long>(sleepMs));
    }
    return !isCanceled();
}

QString SageMallHttp::failureMessage(const SageMallHttpReply& reply)
{
    if (reply.m_status == SAGE_HTTP_STATUS_NONE) {
        return SAGE_UI_MALL_CONNECT_NETWORK.arg(reply.m_networkError);
    }
    const QString body = QString::fromUtf8(reply.m_body);
    QString reason = SAGE_UI_MALL_CONNECT_FAILED.arg(reply.m_status);
    if (reply.m_status == SAGE_HTTP_UNAUTHORIZED || reply.m_status == SAGE_HTTP_BAD_REQUEST) {
        reason = SAGE_UI_MALL_CONNECT_BAD_KEY;
    } else if (reply.m_status == SAGE_HTTP_FORBIDDEN) {
        static thread_local const QRegularExpression ipWordPattern(SAGE_HTTP_IP_WORD_PATTERN);
        const bool isIpRejected = body.contains(ipWordPattern);
        reason = isIpRejected ? SAGE_UI_MALL_CONNECT_BAD_IP : SAGE_UI_MALL_CONNECT_FORBIDDEN;
    }
    return SAGE_UI_MALL_CONNECT_DETAIL.arg(reason, body.left(SAGE_MALL_CONNECTION_BODY_PREVIEW));
}

bool SageMallHttp::readAccessToken(const SageMallHttpReply& reply, QString& outAccessToken, QString& outError)
{
    outAccessToken = QJsonDocument::fromJson(reply.m_body).object().value(SAGE_MALL_ACCESS_TOKEN_KEY).toString();
    if (outAccessToken.isEmpty()) {
        outError =
            SAGE_UI_MALL_CONNECT_DETAIL.arg(SAGE_UI_MALL_CONNECT_NO_ACCESS_TOKEN.arg(SAGE_MALL_ACCESS_TOKEN_KEY),
                                            QString::fromUtf8(reply.m_body).left(SAGE_MALL_CONNECTION_BODY_PREVIEW));
        return false;
    }
    return true;
}

QByteArray SageMallHttp::formBody(const QList<std::pair<QString, QString>>& fields)
{
    QByteArray body;
    for (const std::pair<QString, QString>& field : fields) {
        if (!body.isEmpty()) {
            body.append(SAGE_HTTP_FORM_PAIR_SEPARATOR);
        }
        body.append(QUrl::toPercentEncoding(field.first));
        body.append(SAGE_HTTP_FORM_KEY_VALUE_SEPARATOR);
        body.append(QUrl::toPercentEncoding(field.second));
    }
    return body;
}

QList<std::pair<QByteArray, QByteArray>>
SageMallHttp::rateLimitHeaders(const QList<std::pair<QByteArray, QByteArray>>& rawHeaders)
{
    QList<std::pair<QByteArray, QByteArray>> headers;
    for (const QByteArray& headerName : SAGE_MALL_RATE_LIMIT_HEADERS) {
        for (const std::pair<QByteArray, QByteArray>& rawHeader : rawHeaders) {
            if (rawHeader.first.toLower() == headerName.toLower()) {
                headers.append({headerName, rawHeader.second});
            }
        }
    }
    return headers;
}
