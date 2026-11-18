#include "infra/mall/SageCafe24ConnectionChecker.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "infra/mall/SageCafe24AccessTokenSource.h"
#include "infra/mall/SageCafe24ApiProbe.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallErrorDetail.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QMap>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QString>
#include <QUrl>
#include <QUrlQuery>

#include <functional>
#include <optional>
#include <utility>

SageCafe24ConnectionChecker::SageCafe24ConnectionChecker(
    const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>& buildApiUrl,
    const std::function<QUrl(const QString& path)>& buildAnalyticsApiUrl, const QString& probeDirectory,
    SageMallRequestLimiter& requestLimiter, const SageCafe24AccessTokenSource& accessTokenSource,
    const SageMallSettingsRepository& settingsRepository)
    : m_buildApiUrl(buildApiUrl)
    , m_buildAnalyticsApiUrl(buildAnalyticsApiUrl)
    , m_probeDirectory(probeDirectory)
    , m_requestLimiter(requestLimiter)
    , m_accessTokenSource(accessTokenSource)
    , m_settingsRepository(settingsRepository)
{
}

SageMall SageCafe24ConnectionChecker::mall() const
{
    return SageMall::Cafe24;
}

QString SageCafe24ConnectionChecker::title() const
{
    return SAGE_UI_MALL_CONNECT_CAFE24_TITLE;
}

QList<SageMallConnectionField> SageCafe24ConnectionChecker::fields() const
{
    return {{SAGE_UI_MALL_CONNECT_FIELD_MALL_ID, false, false, true},
            {SAGE_UI_MALL_CONNECT_FIELD_CLIENT_ID, false, false, true},
            {SAGE_UI_MALL_CONNECT_FIELD_CLIENT_SECRET, true, false, true},
            {SAGE_UI_MALL_CONNECT_FIELD_REDIRECT_URI, false},
            {SAGE_UI_MALL_CONNECT_FIELD_AUTH_CODE, false, true}};
}

bool SageCafe24ConnectionChecker::hasAuthorizationStep() const
{
    return true;
}

SageMallSavedConnectionDto SageCafe24ConnectionChecker::savedConnection() const
{
    return m_settingsRepository.savedConnection(mall(), fields());
}

bool SageCafe24ConnectionChecker::authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const
{
    if (!m_buildApiUrl(values.at(static_cast<int>(SageCafe24Field::MallId)), SAGE_CAFE24_AUTHORIZE_PATH, outUrl,
                       outError)) {
        return false;
    }
    QUrlQuery query;
    query.addQueryItem(SAGE_OAUTH_KEY_RESPONSE_TYPE, SAGE_OAUTH_RESPONSE_TYPE_CODE);
    query.addQueryItem(SAGE_OAUTH_KEY_CLIENT_ID, values.at(static_cast<int>(SageCafe24Field::ClientId)));
    query.addQueryItem(SAGE_OAUTH_KEY_STATE, SAGE_CAFE24_STATE);
    query.addQueryItem(SAGE_OAUTH_KEY_REDIRECT_URI, values.at(static_cast<int>(SageCafe24Field::RedirectUri)));
    query.addQueryItem(SAGE_OAUTH_KEY_SCOPE, SAGE_CAFE24_SCOPES.join(SAGE_CAFE24_SCOPE_SEPARATOR));
    outUrl.setQuery(query);
    return true;
}

bool SageCafe24ConnectionChecker::check(const QStringList& enteredValues, const std::function<bool()>& isCanceled,
                                        SageMallProbeFileDto& outProbeFile,
                                        SageMallCredentialsSaveDto& outCredentialsSave, QString& outError) const
{
    const QStringList values = m_settingsRepository.connectionValues(mall(), fields(), enteredValues);
    const QString& mallId = values.at(static_cast<int>(SageCafe24Field::MallId));
    const bool isSavedAuthorizationUsed = values.at(static_cast<int>(SageCafe24Field::AuthorizationCode)).isEmpty();
    QString accessToken;
    QByteArray tokenBody;
    if (isSavedAuthorizationUsed) {
        if (!savedAccessToken(values, isCanceled, accessToken, outError)) {
            return false;
        }
    } else if (!issueAccessToken(values, isCanceled, accessToken, tokenBody, outError)) {
        return false;
    }

    QNetworkRequest countRequest;
    if (!ordersCountRequest(mallId, accessToken, countRequest, outError)) {
        return false;
    }
    SageMallHttpReply countReply =
        SageMallHttp::get([&countRequest]() { return countRequest; }, mall(), m_requestLimiter, isCanceled);
    if (isSavedAuthorizationUsed && countReply.m_status == SAGE_HTTP_UNAUTHORIZED) {
        QString renewedAccessToken;
        if (!renewSavedAccessToken(accessToken, isCanceled, renewedAccessToken, outError) ||
            !ordersCountRequest(mallId, renewedAccessToken, countRequest, outError)) {
            return false;
        }
        accessToken = renewedAccessToken;
        countReply =
            SageMallHttp::get([&countRequest]() { return countRequest; }, mall(), m_requestLimiter, isCanceled);
    }
    if (countReply.m_isCanceled) {
        outError = mallErrorLine(mallAppError(SAGE_MALL_ERROR_CANCELED, mall()));
        return false;
    }
    if (countReply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::failureMessage(countReply);
        return false;
    }

    outCredentialsSave.m_isSaved = isSavedAuthorizationUsed
                                       ? saveRedirectUri(values, outCredentialsSave.m_error)
                                       : saveCredentials(values, tokenBody, outCredentialsSave.m_error);

    const QDateTime measuredAt = currentKstDateTime();
    SageMallProbeReport report(mall(), measuredAt, QCoreApplication::applicationVersion());
    if (!SageCafe24ApiProbe::run(m_buildApiUrl, m_buildAnalyticsApiUrl, mallId, accessToken, tokenBody,
                                 measuredAt.date(), m_requestLimiter, isCanceled, report)) {
        outError = mallErrorLine(mallAppError(SAGE_MALL_ERROR_CANCELED, mall()));
        return false;
    }
    outProbeFile.m_isSaved = report.save(m_probeDirectory, outProbeFile.m_fileName, outProbeFile.m_error);
    return true;
}

bool SageCafe24ConnectionChecker::issueAccessToken(const QStringList& values, const std::function<bool()>& isCanceled,
                                                   QString& outAccessToken, QByteArray& outTokenBody,
                                                   QString& outError) const
{
    const QString& mallId = values.at(static_cast<int>(SageCafe24Field::MallId));
    const QString& clientId = values.at(static_cast<int>(SageCafe24Field::ClientId));
    const QString& clientSecret = values.at(static_cast<int>(SageCafe24Field::ClientSecret));
    const QString& redirectUri = values.at(static_cast<int>(SageCafe24Field::RedirectUri));
    const QString code = authorizationCode(values.at(static_cast<int>(SageCafe24Field::AuthorizationCode)));

    QUrl tokenUrl;
    if (!m_buildApiUrl(mallId, SAGE_CAFE24_TOKEN_PATH, tokenUrl, outError)) {
        return false;
    }
    const QNetworkRequest tokenRequest = basicAuthorizedRequest(tokenUrl, clientId, clientSecret);
    const QByteArray body = SageMallHttp::formBody({{SAGE_OAUTH_KEY_GRANT_TYPE, SAGE_OAUTH_GRANT_AUTHORIZATION_CODE},
                                                    {SAGE_OAUTH_KEY_CODE, code},
                                                    {SAGE_OAUTH_KEY_REDIRECT_URI, redirectUri}});
    const SageMallHttpReply tokenReply = SageMallHttp::postForm(
        [&tokenRequest]() { return tokenRequest; }, [&body]() { return body; }, mall(), m_requestLimiter, isCanceled);
    if (tokenReply.m_isCanceled) {
        outError = mallErrorLine(mallAppError(SAGE_MALL_ERROR_CANCELED, mall()));
        return false;
    }
    if (tokenReply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::tokenFailureMessage(tokenReply);
        return false;
    }
    SageMallFetchErrorDto accessTokenError;
    if (!SageMallHttp::readAccessToken(tokenReply, outAccessToken, accessTokenError)) {
        outError = SageMallHttp::detailMessage(accessTokenError);
        return false;
    }
    outTokenBody = tokenReply.m_body;
    return true;
}

bool SageCafe24ConnectionChecker::savedAccessToken(const QStringList& values, const std::function<bool()>& isCanceled,
                                                   QString& outAccessToken, QString& outError) const
{
    const QList<std::pair<SageCafe24Field, QString>> authorizationKeys = {
        {SageCafe24Field::MallId, SAGE_MALL_KEY_MALL_ID},
        {SageCafe24Field::ClientId, SAGE_MALL_KEY_CLIENT_ID},
        {SageCafe24Field::ClientSecret, SAGE_MALL_KEY_CLIENT_SECRET}};
    for (const std::pair<SageCafe24Field, QString>& authorizationKey : authorizationKeys) {
        if (m_settingsRepository.credential(mall(), authorizationKey.second) !=
            values.at(static_cast<int>(authorizationKey.first))) {
            outError = SAGE_UI_MALL_CONNECT_EMPTY;
            return false;
        }
    }
    if (savedConnection().m_authorizationState != SageMallAuthorizationState::Valid) {
        outError = SAGE_UI_MALL_CONNECT_EMPTY;
        return false;
    }
    SageCafe24AccessToken accessToken;
    SageMallFetchErrorDto accessTokenError;
    if (!m_accessTokenSource.accessToken(isCanceled, accessToken, accessTokenError)) {
        outError = SageMallHttp::detailMessage(accessTokenError);
        return false;
    }
    outAccessToken = accessToken.m_value;
    return true;
}

bool SageCafe24ConnectionChecker::renewSavedAccessToken(const QString& rejectedAccessToken,
                                                        const std::function<bool()>& isCanceled,
                                                        QString& outAccessToken, QString& outError) const
{
    SageCafe24AccessToken renewedAccessToken;
    SageCafe24TokenFailure failure = SageCafe24TokenFailure::None;
    SageMallFetchErrorDto renewError;
    if (!m_accessTokenSource.renewAccessToken(rejectedAccessToken, isCanceled, renewedAccessToken, failure,
                                              renewError)) {
        outError = SageMallHttp::detailMessage(renewError);
        return false;
    }
    outAccessToken = renewedAccessToken.m_value;
    return true;
}

bool SageCafe24ConnectionChecker::ordersCountRequest(const QString& mallId, const QString& accessToken,
                                                     QNetworkRequest& outRequest, QString& outError) const
{
    const QString yesterday = currentKstDateTime().date().addDays(-SAGE_SALES_ONE_DAY).toString(Qt::ISODate);
    QUrl countUrl;
    if (!m_buildApiUrl(mallId, SAGE_CAFE24_ORDERS_COUNT_PATH, countUrl, outError)) {
        return false;
    }
    QUrlQuery countQuery;
    countQuery.addQueryItem(SAGE_CAFE24_QUERY_START_DATE, yesterday);
    countQuery.addQueryItem(SAGE_CAFE24_QUERY_END_DATE, yesterday);
    countUrl.setQuery(countQuery);
    outRequest = QNetworkRequest(countUrl);
    outRequest.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION, SAGE_MALL_BEARER_FORMAT.arg(accessToken).toUtf8());
    return true;
}

bool SageCafe24ConnectionChecker::saveRedirectUri(const QStringList& values, QString& outError) const
{
    SageMallFetchErrorDto saveError;
    if (!m_settingsRepository.saveCheckedConnection(
            mall(), {{SAGE_MALL_KEY_REDIRECT_URI, values.at(static_cast<int>(SageCafe24Field::RedirectUri))}},
            saveError)) {
        outError = mallErrorLine(saveError);
        return false;
    }
    return true;
}

bool SageCafe24ConnectionChecker::saveCredentials(const QStringList& values, const QByteArray& tokenBody,
                                                  QString& outError) const
{
    QMap<QString, QString> credentials;
    if (!refreshTokenCredentials(tokenBody, credentials, outError)) {
        return false;
    }
    credentials.insert(SAGE_MALL_KEY_MALL_ID, values.at(static_cast<int>(SageCafe24Field::MallId)));
    credentials.insert(SAGE_MALL_KEY_CLIENT_ID, values.at(static_cast<int>(SageCafe24Field::ClientId)));
    credentials.insert(SAGE_MALL_KEY_CLIENT_SECRET, values.at(static_cast<int>(SageCafe24Field::ClientSecret)));
    credentials.insert(SAGE_MALL_KEY_REDIRECT_URI, values.at(static_cast<int>(SageCafe24Field::RedirectUri)));
    SageMallFetchErrorDto saveError;
    if (!m_settingsRepository.saveCheckedConnection(mall(), credentials, saveError)) {
        outError = mallErrorLine(saveError);
        return false;
    }
    return true;
}

bool SageCafe24ConnectionChecker::refreshTokenCredentials(const QByteArray& tokenBody,
                                                          QMap<QString, QString>& outCredentials, QString& outError)
{
    const QJsonObject token = QJsonDocument::fromJson(tokenBody).object();
    const QJsonValue refreshToken = token.value(SAGE_CAFE24_KEY_REFRESH_TOKEN);
    if (!refreshToken.isString() || refreshToken.toString().isEmpty()) {
        outError = SAGE_UI_MALL_CONNECT_NO_ACCESS_TOKEN.arg(SAGE_CAFE24_KEY_REFRESH_TOKEN);
        return false;
    }
    QMap<QString, QString> credentials;
    credentials.insert(SAGE_MALL_KEY_REFRESH_TOKEN, refreshToken.toString());
    const QJsonValue refreshTokenExpiresAt = token.value(SAGE_CAFE24_KEY_REFRESH_TOKEN_EXPIRES_AT);
    if (refreshTokenExpiresAt.isString() && !refreshTokenExpiresAt.toString().isEmpty()) {
        credentials.insert(SAGE_MALL_KEY_REFRESH_TOKEN_EXPIRES_AT, refreshTokenExpiresAt.toString());
    }
    outCredentials = credentials;
    return true;
}

QNetworkRequest SageCafe24ConnectionChecker::basicAuthorizedRequest(const QUrl& url, const QString& clientId,
                                                                    const QString& clientSecret)
{
    QNetworkRequest request(url);
    const QByteArray credential = SAGE_HTTP_BASIC_CREDENTIAL_FORMAT.arg(clientId, clientSecret).toUtf8().toBase64();
    request.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION,
                         SAGE_HTTP_BASIC_FORMAT.arg(QString::fromLatin1(credential)).toUtf8());
    return request;
}

QString SageCafe24ConnectionChecker::authorizationCode(const QString& pastedText)
{
    const QUrlQuery pastedQuery(QUrl(pastedText).query());
    if (!pastedQuery.hasQueryItem(SAGE_OAUTH_KEY_CODE)) {
        return pastedText;
    }
    return pastedQuery.queryItemValue(SAGE_OAUTH_KEY_CODE, QUrl::FullyDecoded);
}

bool SageCafe24ConnectionChecker::apiUrl(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)
{
    static thread_local const QRegularExpression mallIdPattern(SAGE_CAFE24_MALL_ID_PATTERN);
    if (!mallIdPattern.match(mallId).hasMatch()) {
        outError = SAGE_UI_MALL_CONNECT_BAD_MALL_ID;
        return false;
    }
    outUrl = QUrl();
    outUrl.setScheme(SAGE_HTTPS_SCHEME);
    outUrl.setHost(SAGE_CAFE24_API_HOST_FORMAT.arg(mallId));
    outUrl.setPath(path);
    return true;
}
