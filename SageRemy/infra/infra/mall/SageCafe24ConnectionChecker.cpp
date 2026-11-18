#include "infra/mall/SageCafe24ConnectionChecker.h"

#include "SageDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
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
#include <QMap>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QString>
#include <QUrl>
#include <QUrlQuery>

#include <functional>

SageCafe24ConnectionChecker::SageCafe24ConnectionChecker(
    const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>& buildApiUrl,
    const std::function<QUrl(const QString& path)>& buildAnalyticsApiUrl, const QString& probeDirectory,
    SageMallRequestLimiter& requestLimiter, const SageMallSettingsRepository& settingsRepository)
    : m_buildApiUrl(buildApiUrl)
    , m_buildAnalyticsApiUrl(buildAnalyticsApiUrl)
    , m_probeDirectory(probeDirectory)
    , m_requestLimiter(requestLimiter)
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
    return {{SAGE_UI_MALL_CONNECT_FIELD_MALL_ID, false},
            {SAGE_UI_MALL_CONNECT_FIELD_CLIENT_ID, false},
            {SAGE_UI_MALL_CONNECT_FIELD_CLIENT_SECRET, true},
            {SAGE_UI_MALL_CONNECT_FIELD_REDIRECT_URI, false},
            {SAGE_UI_MALL_CONNECT_FIELD_AUTH_CODE, false, true}};
}

bool SageCafe24ConnectionChecker::hasAuthorizationStep() const
{
    return true;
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

bool SageCafe24ConnectionChecker::check(const QStringList& values, const std::function<bool()>& isCanceled,
                                        SageMallProbeFileDto& outProbeFile,
                                        SageMallCredentialsSaveDto& outCredentialsSave, QString& outError) const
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
        outError = mallErrorLine(mallFetchError(SAGE_MALL_ERROR_CANCELED, mall()));
        return false;
    }
    if (tokenReply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::tokenFailureMessage(tokenReply);
        return false;
    }
    QString accessToken;
    SageMallFetchErrorDto accessTokenError;
    if (!SageMallHttp::readAccessToken(tokenReply, accessToken, accessTokenError)) {
        outError = SageMallHttp::detailMessage(accessTokenError);
        return false;
    }

    const QString yesterday = QDate::currentDate().addDays(-SAGE_SALES_ONE_DAY).toString(Qt::ISODate);
    QUrl countUrl;
    if (!m_buildApiUrl(mallId, SAGE_CAFE24_ORDERS_COUNT_PATH, countUrl, outError)) {
        return false;
    }
    QUrlQuery countQuery;
    countQuery.addQueryItem(SAGE_CAFE24_QUERY_START_DATE, yesterday);
    countQuery.addQueryItem(SAGE_CAFE24_QUERY_END_DATE, yesterday);
    countUrl.setQuery(countQuery);
    QNetworkRequest countRequest(countUrl);
    countRequest.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION, SAGE_MALL_BEARER_FORMAT.arg(accessToken).toUtf8());
    const SageMallHttpReply countReply =
        SageMallHttp::get([&countRequest]() { return countRequest; }, mall(), m_requestLimiter, isCanceled);
    if (countReply.m_isCanceled) {
        outError = mallErrorLine(mallFetchError(SAGE_MALL_ERROR_CANCELED, mall()));
        return false;
    }
    if (countReply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::failureMessage(countReply);
        return false;
    }

    outCredentialsSave.m_isSaved = saveCredentials(values, tokenReply.m_body, outCredentialsSave.m_error);

    SageMallProbeReport report(mall(), QDateTime::currentDateTime(), QCoreApplication::applicationVersion());
    if (!SageCafe24ApiProbe::run(m_buildApiUrl, m_buildAnalyticsApiUrl, mallId, accessToken, tokenReply.m_body,
                                 QDate::currentDate(), m_requestLimiter, isCanceled, report)) {
        outError = mallErrorLine(mallFetchError(SAGE_MALL_ERROR_CANCELED, mall()));
        return false;
    }
    outProbeFile.m_isSaved = report.save(m_probeDirectory, outProbeFile.m_fileName, outProbeFile.m_error);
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
    SageMallFetchErrorDto saveError;
    if (!m_settingsRepository.saveCredentials(mall(), credentials, saveError)) {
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
