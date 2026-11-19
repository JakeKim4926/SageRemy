#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QList>
#include <QString>

#include <functional>
#include <optional>
#include <utility>

class QDeadlineTimer;
class QNetworkRequest;
class SageMallRequestLimiter;

struct SageMallHttpReply
{
    int m_status = SAGE_HTTP_STATUS_NONE;
    QByteArray m_body{};
    QString m_networkError{};
    QList<std::pair<QByteArray, QByteArray>> m_rateLimitHeaders{};
    bool m_isCanceled = false;
    bool m_isTimedOut = false;
    std::optional<qint64> m_rateLimitHoldRemainingMs{};
};

struct SageMallRetryDecision
{
    bool m_isRateLimited = false;
    std::optional<qint64> m_waitMs{};
    bool m_canRetry = false;
};

class SageMallHttp
{
public:
    static SageMallHttpReply get(const std::function<QNetworkRequest()>& buildRequest, SageMall mall,
                                 SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled);
    static SageMallHttpReply postForm(const std::function<QNetworkRequest()>& buildRequest,
                                      const std::function<QByteArray()>& buildBody, SageMall mall,
                                      SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled);
    static bool waitForInterval(qint64 intervalMs, const std::function<bool()>& isCanceled);
    static bool waitForDeadline(const QDeadlineTimer& deadline, const std::function<bool()>& isCanceled);
    static bool isSuccessStatus(int status);
    static bool isTransientFailure(const SageMallHttpReply& reply);
    static SageMallRetryDecision retryDecision(const SageMallHttpReply& reply);
    static SageMallFetchErrorDto failureError(const SageMallHttpReply& reply);
    static SageMallFetchErrorDto tokenFailureError(const SageMallHttpReply& reply);
    static QString failureMessage(const SageMallHttpReply& reply);
    static QString tokenFailureMessage(const SageMallHttpReply& reply);
    static QString detailMessage(const SageMallFetchErrorDto& error);
    static QString serverResponsePreview(const QByteArray& body);
    static SageMallFetchErrorDto responseError(const QString& cause, const QString& detail, const QByteArray& body);
    static void setServerResponse(SageMallFetchErrorDto& error, const QByteArray& body);
    static void resolveResponseValueError(SageMallFetchErrorDto& error, const QByteArray& body);
    static QString maskedSecrets(const QString& text);
    static bool readAccessToken(const SageMallHttpReply& reply, QString& outAccessToken,
                                SageMallFetchErrorDto& outError);
    static QByteArray formBody(const QList<std::pair<QString, QString>>& fields);
    static QList<std::pair<QByteArray, QByteArray>>
    rateLimitHeaders(const QList<std::pair<QByteArray, QByteArray>>& rawHeaders);

private:
    static SageMallFetchErrorDto failureError(const SageMallHttpReply& reply, const QString& badRequestReason);
};
