#include "infra/mall/SageMallHttp.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallErrorDetail.h"
#include "infra/mall/SageMallRequestLimiter.h"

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
#include <QStringList>
#include <QThread>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <chrono>
#include <functional>
#include <optional>
#include <utility>

namespace {

enum class SageMallHttpMethod
{
    Get,
    Post
};

bool isTransferTimeoutError(QNetworkReply::NetworkError networkError)
{
    return networkError == QNetworkReply::OperationCanceledError || networkError == QNetworkReply::TimeoutError;
}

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
    const QNetworkReply::NetworkError networkError = reply->error();
    if (!result.m_isCanceled && isTransferTimeoutError(networkError)) {
        result.m_isTimedOut = true;
        result.m_status = SAGE_HTTP_STATUS_NONE;
    }
    if (networkError != QNetworkReply::NoError && SageMallHttp::isSuccessStatus(result.m_status)) {
        result.m_status = SAGE_HTTP_STATUS_NONE;
    }
    return result;
}

SageMallHttpReply canceledReply()
{
    SageMallHttpReply reply;
    reply.m_isCanceled = true;
    return reply;
}

SageMallHttpReply heldReply(qint64 holdRemainingMs)
{
    SageMallHttpReply reply;
    reply.m_rateLimitHoldRemainingMs = holdRemainingMs;
    return reply;
}

bool isErrorReply(const SageMallHttpReply& reply)
{
    if (reply.m_isCanceled) {
        return false;
    }
    return !SageMallHttp::isSuccessStatus(reply.m_status);
}

SageMallHttpReply sendInTurn(const std::function<QNetworkRequest()>& buildRequest, SageMallHttpMethod method,
                             const std::function<QByteArray()>& buildBody, SageMall mall,
                             SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled)
{
    qint64 holdRemainingMs = SAGE_MALL_RATE_LIMIT_HOLD_NONE_MS;
    const SageMallTurnResult turn = limiter.waitForTurn(mall, isCanceled, holdRemainingMs);
    if (turn == SageMallTurnResult::Canceled) {
        return canceledReply();
    }
    if (turn == SageMallTurnResult::Held) {
        return heldReply(holdRemainingMs);
    }
    QNetworkRequest request = buildRequest();
    request.setTransferTimeout(SAGE_MALL_CONNECTION_TIMEOUT_MS);
    if (method == SageMallHttpMethod::Post) {
        request.setHeader(QNetworkRequest::ContentTypeHeader, SAGE_MALL_FORM_CONTENT_TYPE);
    }
    const SageMallHttpReply reply = sendAndWait(request, method, buildBody(), isCanceled);
    if (isErrorReply(reply)) {
        limiter.recordError(mall);
    }
    return reply;
}

void holdTurnsForRetryWait(const SageMallRetryDecision& decision, SageMall mall, SageMallRequestLimiter& limiter)
{
    if (decision.m_waitMs.has_value()) {
        limiter.holdTurnsUntil(mall, QDeadlineTimer(decision.m_waitMs.value(), Qt::PreciseTimer));
    }
}

SageMallHttpReply sendWithRetry(const std::function<QNetworkRequest()>& buildRequest, SageMallHttpMethod method,
                                const std::function<QByteArray()>& buildBody, SageMall mall,
                                SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled)
{
    const SageMallHttpReply reply = sendInTurn(buildRequest, method, buildBody, mall, limiter, isCanceled);
    const SageMallRetryDecision decision = SageMallHttp::retryDecision(reply);
    holdTurnsForRetryWait(decision, mall, limiter);
    const bool isTransientGetFailure = method == SageMallHttpMethod::Get && SageMallHttp::isTransientFailure(reply);
    if (!decision.m_canRetry && !isTransientGetFailure) {
        return reply;
    }
    const SageMallHttpReply retryReply = sendInTurn(buildRequest, method, buildBody, mall, limiter, isCanceled);
    holdTurnsForRetryWait(SageMallHttp::retryDecision(retryReply), mall, limiter);
    if (isTransientGetFailure && retryReply.m_rateLimitHoldRemainingMs.has_value()) {
        return reply;
    }
    return retryReply;
}

QByteArray emptyBody()
{
    return {};
}

QString secretKeyPattern()
{
    QStringList escapedKeys;
    for (const QString& key : SAGE_MALL_SECRET_KEYS) {
        escapedKeys.append(QRegularExpression::escape(key));
    }
    return escapedKeys.join(SAGE_MALL_SECRET_KEY_PATTERN_SEPARATOR);
}

}

SageMallHttpReply SageMallHttp::get(const std::function<QNetworkRequest()>& buildRequest, SageMall mall,
                                    SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled)
{
    return sendWithRetry(buildRequest, SageMallHttpMethod::Get, emptyBody, mall, limiter, isCanceled);
}

SageMallHttpReply SageMallHttp::postForm(const std::function<QNetworkRequest()>& buildRequest,
                                         const std::function<QByteArray()>& buildBody, SageMall mall,
                                         SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled)
{
    return sendWithRetry(buildRequest, SageMallHttpMethod::Post, buildBody, mall, limiter, isCanceled);
}

bool SageMallHttp::waitForInterval(qint64 intervalMs, const std::function<bool()>& isCanceled)
{
    return waitForDeadline(QDeadlineTimer(intervalMs, Qt::PreciseTimer), isCanceled);
}

bool SageMallHttp::waitForDeadline(const QDeadlineTimer& deadline, const std::function<bool()>& isCanceled)
{
    while (!deadline.hasExpired()) {
        if (isCanceled()) {
            return false;
        }
        const qint64 sleepMs = std::min<qint64>(SAGE_MALL_CANCEL_POLL_MS, deadline.remainingTime());
        QThread::msleep(static_cast<unsigned long>(sleepMs));
    }
    return !isCanceled();
}

bool SageMallHttp::isSuccessStatus(int status)
{
    return status >= SAGE_HTTP_SUCCESS_FIRST && status < SAGE_HTTP_SUCCESS_END;
}

bool SageMallHttp::isTransientFailure(const SageMallHttpReply& reply)
{
    if (reply.m_isCanceled || reply.m_rateLimitHoldRemainingMs.has_value()) {
        return false;
    }
    return reply.m_status == SAGE_HTTP_STATUS_NONE ||
           (reply.m_status >= SAGE_HTTP_SERVER_ERROR_FIRST && reply.m_status < SAGE_HTTP_SERVER_ERROR_END);
}

SageMallRetryDecision SageMallHttp::retryDecision(const SageMallHttpReply& reply)
{
    SageMallRetryDecision decision;
    if (reply.m_status != SAGE_HTTP_TOO_MANY_REQUESTS) {
        return decision;
    }
    decision.m_isRateLimited = true;
    for (const std::pair<QByteArray, QByteArray>& header : reply.m_rateLimitHeaders) {
        if (!SAGE_MALL_RETRY_WAIT_HEADERS.contains(header.first)) {
            continue;
        }
        bool isNumber = false;
        const int waitSeconds = header.second.trimmed().toInt(&isNumber);
        if (!isNumber || waitSeconds < SAGE_MALL_RETRY_WAIT_MIN_SECONDS) {
            continue;
        }
        const qint64 waitMs = std::chrono::milliseconds(std::chrono::seconds(waitSeconds)).count();
        decision.m_waitMs = std::max(decision.m_waitMs.value_or(waitMs), waitMs);
    }
    decision.m_canRetry = decision.m_waitMs.has_value() && decision.m_waitMs.value() <= SAGE_MALL_RETRY_WAIT_MAX_MS;
    return decision;
}

SageMallFetchErrorDto SageMallHttp::failureError(const SageMallHttpReply& reply)
{
    return failureError(reply, SAGE_UI_MALL_CONNECT_REQUEST_REJECTED.arg(SAGE_HTTP_BAD_REQUEST));
}

SageMallFetchErrorDto SageMallHttp::tokenFailureError(const SageMallHttpReply& reply)
{
    return failureError(reply, SAGE_UI_MALL_CONNECT_BAD_KEY);
}

QString SageMallHttp::failureMessage(const SageMallHttpReply& reply)
{
    return detailMessage(failureError(reply));
}

QString SageMallHttp::tokenFailureMessage(const SageMallHttpReply& reply)
{
    return detailMessage(tokenFailureError(reply));
}

QString SageMallHttp::detailMessage(const SageMallFetchErrorDto& error)
{
    const QString errorLine = mallErrorLine(error);
    if (error.m_serverResponse.isEmpty()) {
        return errorLine;
    }
    return SAGE_UI_MALL_CONNECT_DETAIL.arg(errorLine, error.m_serverResponse);
}

QString SageMallHttp::serverResponsePreview(const QByteArray& body)
{
    return maskedSecrets(QString::fromUtf8(body)).left(SAGE_MALL_CONNECTION_BODY_PREVIEW);
}

SageMallFetchErrorDto SageMallHttp::responseError(const QString& cause, const QString& detail, const QByteArray& body)
{
    SageMallFetchErrorDto error;
    error.m_cause = cause;
    error.m_detail = detail;
    setServerResponse(error, body);
    return error;
}

void SageMallHttp::setServerResponse(SageMallFetchErrorDto& error, const QByteArray& body)
{
    error.m_serverResponse = serverResponsePreview(body);
    error.m_serverResponseState =
        error.m_serverResponse.isEmpty() ? SageMallServerResponseState::Missing : SageMallServerResponseState::Raw;
}

void SageMallHttp::resolveResponseValueError(SageMallFetchErrorDto& error, const QByteArray& body)
{
    if (error.m_serverResponseState != SageMallServerResponseState::TooLong) {
        return;
    }
    if (maskedSecrets(QString::fromUtf8(body)).size() <= SAGE_MALL_CONNECTION_BODY_PREVIEW) {
        setServerResponse(error, body);
        return;
    }
    error.m_serverResponseBytes = body.size();
}

QString SageMallHttp::maskedSecrets(const QString& text)
{
    static thread_local const QRegularExpression jsonSecretPattern(
        SAGE_MALL_SECRET_JSON_PATTERN_FORMAT.arg(secretKeyPattern()), QRegularExpression::CaseInsensitiveOption);
    static thread_local const QRegularExpression fieldSecretPattern(
        SAGE_MALL_SECRET_FIELD_PATTERN_FORMAT.arg(secretKeyPattern()), QRegularExpression::CaseInsensitiveOption);
    static thread_local const QRegularExpression headerSecretPattern(
        SAGE_MALL_SECRET_HEADER_PATTERN_FORMAT.arg(
            QRegularExpression::escape(QString::fromLatin1(SAGE_HTTP_HEADER_AUTHORIZATION))),
        QRegularExpression::CaseInsensitiveOption);
    QString masked = text;
    masked.replace(jsonSecretPattern, SAGE_MALL_SECRET_JSON_REPLACEMENT_FORMAT.arg(SAGE_MALL_SECRET_MASK));
    masked.replace(fieldSecretPattern, SAGE_MALL_SECRET_PREFIX_REPLACEMENT_FORMAT.arg(SAGE_MALL_SECRET_MASK));
    masked.replace(headerSecretPattern, SAGE_MALL_SECRET_PREFIX_REPLACEMENT_FORMAT.arg(SAGE_MALL_SECRET_MASK));
    return masked;
}

SageMallFetchErrorDto SageMallHttp::failureError(const SageMallHttpReply& reply, const QString& badRequestReason)
{
    SageMallFetchErrorDto error;
    error.m_serverResponseState = SageMallServerResponseState::Missing;
    if (reply.m_rateLimitHoldRemainingMs.has_value()) {
        const std::chrono::seconds holdSeconds = std::chrono::ceil<std::chrono::seconds>(
            std::chrono::milliseconds(reply.m_rateLimitHoldRemainingMs.value()));
        error.m_cause = SAGE_UI_MALL_CONNECT_RATE_LIMIT_HELD.arg(holdSeconds.count());
        return error;
    }
    if (reply.m_isTimedOut) {
        const std::chrono::seconds timeoutSeconds =
            std::chrono::ceil<std::chrono::seconds>(std::chrono::milliseconds(SAGE_MALL_CONNECTION_TIMEOUT_MS));
        error.m_cause = SAGE_UI_MALL_CONNECT_TIMEOUT.arg(timeoutSeconds.count());
        return error;
    }
    if (reply.m_status == SAGE_HTTP_STATUS_NONE) {
        error.m_cause = SAGE_UI_MALL_CONNECT_NETWORK.arg(reply.m_networkError);
        return error;
    }
    const QString body = QString::fromUtf8(reply.m_body);
    error.m_cause = SAGE_UI_MALL_CONNECT_FAILED.arg(reply.m_status);
    if (reply.m_status == SAGE_HTTP_UNAUTHORIZED) {
        error.m_cause = SAGE_UI_MALL_CONNECT_BAD_KEY;
    } else if (reply.m_status == SAGE_HTTP_BAD_REQUEST) {
        error.m_cause = badRequestReason;
    } else if (reply.m_status == SAGE_HTTP_FORBIDDEN) {
        static thread_local const QRegularExpression ipWordPattern(SAGE_HTTP_IP_WORD_PATTERN);
        const bool isIpRejected = body.contains(ipWordPattern);
        error.m_cause = isIpRejected ? SAGE_UI_MALL_CONNECT_BAD_IP : SAGE_UI_MALL_CONNECT_FORBIDDEN;
    }
    setServerResponse(error, reply.m_body);
    return error;
}

bool SageMallHttp::readAccessToken(const SageMallHttpReply& reply, QString& outAccessToken,
                                   SageMallFetchErrorDto& outError)
{
    outAccessToken = QJsonDocument::fromJson(reply.m_body).object().value(SAGE_MALL_ACCESS_TOKEN_KEY).toString();
    if (outAccessToken.isEmpty()) {
        outError = responseError(SAGE_UI_MALL_CONNECT_NO_ACCESS_TOKEN.arg(SAGE_MALL_ACCESS_TOKEN_KEY), QString(),
                                 reply.m_body);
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
