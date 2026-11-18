#include "infra/mall/SageCafe24AccessTokenSource.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "infra/SageInfraLog.h"
#include "infra/mall/SageCafe24ConnectionChecker.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallErrorDetail.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QMutexLocker>
#include <QNetworkRequest>
#include <QString>
#include <QTimeZone>
#include <QUrl>

#include <chrono>
#include <functional>
#include <optional>

namespace {

bool hasTimeZone(const QDateTime& time)
{
    return time.timeSpec() != Qt::LocalTime;
}

QDateTime asUtcWhenLocal(const QDateTime& time)
{
    if (hasTimeZone(time)) {
        return time;
    }
    QDateTime utcTime = time;
    utcTime.setTimeZone(QTimeZone::utc());
    return utcTime;
}

}

SageCafe24AccessTokenSource::SageCafe24AccessTokenSource(
    const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>& buildApiUrl,
    SageMallRequestLimiter& requestLimiter, const SageMallSettingsRepository& settingsRepository)
    : m_buildApiUrl(buildApiUrl)
    , m_requestLimiter(requestLimiter)
    , m_settingsRepository(settingsRepository)
{
}

bool SageCafe24AccessTokenSource::accessToken(const std::function<bool()>& isCanceled,
                                              SageCafe24AccessToken& outAccessToken,
                                              SageMallFetchErrorDto& outError) const
{
    SageCafe24TokenFailure failure = SageCafe24TokenFailure::None;
    return provideAccessToken(std::nullopt, isCanceled, outAccessToken, failure, outError);
}

bool SageCafe24AccessTokenSource::renewAccessToken(const QString& rejectedAccessToken,
                                                   const std::function<bool()>& isCanceled,
                                                   SageCafe24AccessToken& outAccessToken,
                                                   SageCafe24TokenFailure& outFailure,
                                                   SageMallFetchErrorDto& outError) const
{
    return provideAccessToken(rejectedAccessToken, isCanceled, outAccessToken, outFailure, outError);
}

std::optional<qint64> SageCafe24AccessTokenSource::accessTokenReuseMs(const QByteArray& tokenBody)
{
    const QJsonObject token = QJsonDocument::fromJson(tokenBody).object();
    const QDateTime issuedAt =
        QDateTime::fromString(token.value(SAGE_CAFE24_KEY_ISSUED_AT).toString(), Qt::ISODateWithMs);
    const QDateTime expiresAt =
        QDateTime::fromString(token.value(SAGE_CAFE24_KEY_EXPIRES_AT).toString(), Qt::ISODateWithMs);
    if (!issuedAt.isValid() || !expiresAt.isValid() || hasTimeZone(issuedAt) != hasTimeZone(expiresAt)) {
        return std::nullopt;
    }
    const std::chrono::milliseconds lifetime(asUtcWhenLocal(issuedAt).msecsTo(asUtcWhenLocal(expiresAt)));
    const std::chrono::milliseconds reuseDuration =
        lifetime - std::chrono::seconds(SAGE_CAFE24_ACCESS_TOKEN_EXPIRY_MARGIN_SECONDS);
    if (reuseDuration <= std::chrono::milliseconds::zero()) {
        return std::nullopt;
    }
    return reuseDuration.count();
}

bool SageCafe24AccessTokenSource::isInvalidGrant(const SageMallHttpReply& reply)
{
    if (reply.m_status != SAGE_HTTP_BAD_REQUEST) {
        return false;
    }
    const QJsonObject error = QJsonDocument::fromJson(reply.m_body).object();
    return error.value(SAGE_OAUTH_KEY_ERROR).toString() == SAGE_OAUTH_ERROR_INVALID_GRANT;
}

bool SageCafe24AccessTokenSource::readKeys(SageCafe24Keys& outKeys, SageMallFetchErrorDto& outError) const
{
    const std::optional<QString> mallId = m_settingsRepository.credential(SageMall::Cafe24, SAGE_MALL_KEY_MALL_ID);
    const std::optional<QString> clientId = m_settingsRepository.credential(SageMall::Cafe24, SAGE_MALL_KEY_CLIENT_ID);
    const std::optional<QString> clientSecret =
        m_settingsRepository.credential(SageMall::Cafe24, SAGE_MALL_KEY_CLIENT_SECRET);
    if (!mallId.has_value() || !clientId.has_value() || !clientSecret.has_value()) {
        outError = mallAppError(SAGE_MALL_ERROR_UNLINKED, SageMall::Cafe24);
        return false;
    }
    outKeys.m_mallId = mallId.value();
    outKeys.m_clientId = clientId.value();
    outKeys.m_clientSecret = clientSecret.value();
    return true;
}

bool SageCafe24AccessTokenSource::provideAccessToken(const std::optional<QString>& rejectedAccessToken,
                                                     const std::function<bool()>& isCanceled,
                                                     SageCafe24AccessToken& outAccessToken,
                                                     SageCafe24TokenFailure& outFailure,
                                                     SageMallFetchErrorDto& outError) const
{
    outFailure = SageCafe24TokenFailure::Other;
    outError = SageMallFetchErrorDto{};
    SageCafe24Keys keys;
    if (!readKeys(keys, outError)) {
        return false;
    }
    const QMutexLocker locker(&m_accessTokenMutex);
    if (rejectedAccessToken.has_value() && m_rememberedAccessToken == rejectedAccessToken.value()) {
        m_rememberedAccessToken.clear();
    }
    if (!saveUnsavedRefreshToken(keys, outError)) {
        outFailure = SageCafe24TokenFailure::CredentialsSaveFailed;
        return false;
    }
    const std::optional<QString> rememberedToken = rememberedAccessToken(keys);
    if (rememberedToken.has_value()) {
        outAccessToken.m_value = rememberedToken.value();
        outAccessToken.m_mallId = keys.m_mallId;
        outAccessToken.m_isReused = true;
        outFailure = SageCafe24TokenFailure::None;
        return true;
    }
    return requestAccessToken(keys, isCanceled, outAccessToken, outFailure, outError);
}

bool SageCafe24AccessTokenSource::saveUnsavedRefreshToken(const SageCafe24Keys& keys,
                                                          SageMallFetchErrorDto& outError) const
{
    if (!m_unsavedRefreshToken.has_value()) {
        return true;
    }
    const SageCafe24UnsavedRefreshToken& unsaved = m_unsavedRefreshToken.value();
    const QString currentRefreshToken = storedRefreshToken();
    const bool isUnsavedRefreshTokenCurrent =
        currentRefreshToken == unsaved.m_replacedRefreshToken ||
        currentRefreshToken == unsaved.m_credentials.value(SAGE_MALL_KEY_REFRESH_TOKEN);
    if (unsaved.m_keys != keys || !isUnsavedRefreshTokenCurrent) {
        m_unsavedRefreshToken.reset();
        return true;
    }
    SageMallFetchErrorDto saveError;
    if (!m_settingsRepository.saveCredentials(SageMall::Cafe24, unsaved.m_credentials, saveError)) {
        outError =
            mallAppError(SAGE_UI_MALL_CONNECT_CREDENTIALS_SAVE_FAILED.arg(saveError.m_cause), saveError.m_detail);
        return false;
    }
    m_unsavedRefreshToken.reset();
    return true;
}

QString SageCafe24AccessTokenSource::storedRefreshToken() const
{
    return m_settingsRepository.credential(SageMall::Cafe24, SAGE_MALL_KEY_REFRESH_TOKEN).value_or(QString());
}

std::optional<QString> SageCafe24AccessTokenSource::rememberedAccessToken(const SageCafe24Keys& keys) const
{
    if (m_rememberedAccessToken.isEmpty() || m_rememberedAccessTokenDeadline.hasExpired() || m_rememberedKeys != keys) {
        return std::nullopt;
    }
    return m_rememberedAccessToken;
}

bool SageCafe24AccessTokenSource::requestAccessToken(const SageCafe24Keys& keys,
                                                     const std::function<bool()>& isCanceled,
                                                     SageCafe24AccessToken& outAccessToken,
                                                     SageCafe24TokenFailure& outFailure,
                                                     SageMallFetchErrorDto& outError) const
{
    const std::optional<QString> refreshToken =
        m_settingsRepository.credential(SageMall::Cafe24, SAGE_MALL_KEY_REFRESH_TOKEN);
    if (!refreshToken.has_value()) {
        outError = mallAppError(SAGE_MALL_ERROR_UNLINKED, SageMall::Cafe24);
        return false;
    }
    if (m_settingsRepository.isRefreshTokenRejected(SageMall::Cafe24, refreshToken.value())) {
        outFailure = SageCafe24TokenFailure::AuthExpired;
        outError = mallAppError(SAGE_UI_MALL_CONNECT_CAFE24_AUTH_EXPIRED, SageMall::Cafe24);
        return false;
    }
    QUrl tokenUrl;
    if (!m_buildApiUrl(keys.m_mallId, SAGE_CAFE24_TOKEN_PATH, tokenUrl, outError.m_cause)) {
        outError.m_serverResponseState = SageMallServerResponseState::NotApplicable;
        return false;
    }
    const SageMallHttpReply reply = requestTokenRenewal(tokenUrl, keys, refreshToken.value(), isCanceled);
    if (reply.m_isCanceled) {
        outError = mallAppError(SAGE_MALL_ERROR_CANCELED, SageMall::Cafe24);
        return false;
    }
    if (isInvalidGrant(reply)) {
        markRefreshTokenRejected(refreshToken.value());
        outFailure = SageCafe24TokenFailure::AuthExpired;
        outError.m_cause = SAGE_UI_MALL_CONNECT_CAFE24_AUTH_EXPIRED;
        SageMallHttp::setServerResponse(outError, reply.m_body);
        return false;
    }
    if (reply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::tokenFailureError(reply);
        return false;
    }

    QMap<QString, QString> refreshTokenCredentials;
    if (!SageCafe24ConnectionChecker::refreshTokenCredentials(reply.m_body, refreshTokenCredentials,
                                                              outError.m_cause)) {
        outFailure = SageCafe24TokenFailure::CredentialsSaveFailed;
        SageMallHttp::setServerResponse(outError, reply.m_body);
        return false;
    }
    SageMallFetchErrorDto saveError;
    bool isSaveFailed = false;
    if (storedRefreshToken() == refreshToken.value()) {
        isSaveFailed = !m_settingsRepository.saveCredentials(SageMall::Cafe24, refreshTokenCredentials, saveError);
    }
    if (isSaveFailed) {
        m_unsavedRefreshToken = SageCafe24UnsavedRefreshToken{keys, refreshToken.value(), refreshTokenCredentials};
    }
    QString accessToken;
    const bool hasAccessToken = SageMallHttp::readAccessToken(reply, accessToken, outError);
    if (hasAccessToken) {
        rememberAccessToken(keys, accessToken, reply.m_body);
    }
    if (isSaveFailed) {
        outFailure = SageCafe24TokenFailure::CredentialsSaveFailed;
        outError =
            mallAppError(SAGE_UI_MALL_CONNECT_CREDENTIALS_SAVE_FAILED.arg(saveError.m_cause), saveError.m_detail);
        return false;
    }
    if (!hasAccessToken) {
        return false;
    }
    outAccessToken.m_value = accessToken;
    outAccessToken.m_mallId = keys.m_mallId;
    outAccessToken.m_isReused = false;
    outFailure = SageCafe24TokenFailure::None;
    return true;
}

void SageCafe24AccessTokenSource::markRefreshTokenRejected(const QString& rejectedRefreshToken) const
{
    if (storedRefreshToken() != rejectedRefreshToken) {
        return;
    }
    SageMallFetchErrorDto saveError;
    if (!m_settingsRepository.saveRejectedRefreshToken(SageMall::Cafe24, rejectedRefreshToken, saveError)) {
        qCWarning(sageInfraLog).noquote()
            << SAGE_CAFE24_LOG_REJECTED_REFRESH_TOKEN_NOT_SAVED.arg(mallErrorLine(saveError));
    }
}

void SageCafe24AccessTokenSource::rememberAccessToken(const SageCafe24Keys& keys, const QString& accessToken,
                                                      const QByteArray& tokenBody) const
{
    const std::optional<qint64> reuseMs = accessTokenReuseMs(tokenBody);
    if (!reuseMs.has_value()) {
        qCWarning(sageInfraLog).noquote()
            << SAGE_CAFE24_LOG_ACCESS_TOKEN_NOT_REMEMBERED.arg(SAGE_CAFE24_KEY_ISSUED_AT, SAGE_CAFE24_KEY_EXPIRES_AT);
        return;
    }
    m_rememberedAccessToken = accessToken;
    m_rememberedKeys = keys;
    m_rememberedAccessTokenDeadline = QDeadlineTimer(reuseMs.value(), Qt::PreciseTimer);
}

SageMallHttpReply SageCafe24AccessTokenSource::requestTokenRenewal(const QUrl& tokenUrl, const SageCafe24Keys& keys,
                                                                   const QString& refreshToken,
                                                                   const std::function<bool()>& isCanceled) const
{
    bool isRequestSent = false;
    return SageMallHttp::postForm(
        [&tokenUrl, &keys]() {
            return SageCafe24ConnectionChecker::basicAuthorizedRequest(tokenUrl, keys.m_clientId, keys.m_clientSecret);
        },
        [&refreshToken, &isRequestSent]() {
            isRequestSent = true;
            return SageMallHttp::formBody({{SAGE_OAUTH_KEY_GRANT_TYPE, SAGE_OAUTH_GRANT_REFRESH_TOKEN},
                                           {SAGE_OAUTH_KEY_REFRESH_TOKEN, refreshToken}});
        },
        SageMall::Cafe24, m_requestLimiter, [&isCanceled, &isRequestSent]() { return !isRequestSent && isCanceled(); });
}
