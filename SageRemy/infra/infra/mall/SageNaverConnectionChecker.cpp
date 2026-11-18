#include "infra/mall/SageNaverConnectionChecker.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "infra/mall/SageBcrypt.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallErrorDetail.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"
#include "infra/mall/SageNaverApiProbe.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QMap>
#include <QNetworkRequest>
#include <QString>
#include <QTimeZone>
#include <QUrl>

#include <functional>

SageNaverConnectionChecker::SageNaverConnectionChecker(const QString& host, const QString& probeDirectory,
                                                       SageMallRequestLimiter& requestLimiter,
                                                       const SageMallSettingsRepository& settingsRepository)
    : m_host(host)
    , m_probeDirectory(probeDirectory)
    , m_requestLimiter(requestLimiter)
    , m_settingsRepository(settingsRepository)
{
}

SageMall SageNaverConnectionChecker::mall() const
{
    return SageMall::Naver;
}

QString SageNaverConnectionChecker::title() const
{
    return SAGE_UI_MALL_CONNECT_NAVER_TITLE;
}

QList<SageMallConnectionField> SageNaverConnectionChecker::fields() const
{
    return {{SAGE_UI_MALL_CONNECT_FIELD_CLIENT_ID, false}, {SAGE_UI_MALL_CONNECT_FIELD_CLIENT_SECRET, true}};
}

bool SageNaverConnectionChecker::hasAuthorizationStep() const
{
    return false;
}

SageMallSavedConnectionDto SageNaverConnectionChecker::savedConnection() const
{
    return m_settingsRepository.savedConnection(mall(), fields());
}

bool SageNaverConnectionChecker::authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const
{
    Q_UNUSED(values)
    Q_UNUSED(outUrl)
    Q_UNUSED(outError)
    return false;
}

bool SageNaverConnectionChecker::check(const QStringList& enteredValues, const std::function<bool()>& isCanceled,
                                       SageMallProbeFileDto& outProbeFile,
                                       SageMallCredentialsSaveDto& outCredentialsSave, QString& outError) const
{
    const QStringList values = m_settingsRepository.connectionValues(mall(), fields(), enteredValues);
    const QString& clientId = values.at(static_cast<int>(SageNaverField::ClientId));
    const QString& clientSecret = values.at(static_cast<int>(SageNaverField::ClientSecret));
    QByteArray tokenBody;
    QString accessToken;
    SageMallFetchErrorDto tokenError;
    if (!requestAccessToken(m_host, clientId, clientSecret, m_requestLimiter, isCanceled, tokenBody, accessToken,
                            tokenError)) {
        outError = SageMallHttp::detailMessage(tokenError);
        return false;
    }

    const QString query = ordersQuery(currentKstDateTime().date().addDays(-SAGE_SALES_ONE_DAY));
    const SageMallHttpReply ordersReply = SageMallHttp::get(
        [this, &query, &accessToken]() {
            QNetworkRequest ordersRequest(QUrl(m_host + SAGE_NAVER_ORDERS_PATH + SAGE_HTTP_QUERY_MARK + query));
            ordersRequest.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION,
                                       SAGE_MALL_BEARER_FORMAT.arg(accessToken).toUtf8());
            return ordersRequest;
        },
        mall(), m_requestLimiter, isCanceled);
    if (ordersReply.m_isCanceled) {
        outError = mallErrorLine(mallAppError(SAGE_MALL_ERROR_CANCELED, mall()));
        return false;
    }
    if (ordersReply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::failureMessage(ordersReply);
        return false;
    }

    outCredentialsSave.m_isSaved = saveCredentials(values, outCredentialsSave.m_error);

    const QDateTime measuredAt = currentKstDateTime();
    SageMallProbeReport report(mall(), measuredAt, QCoreApplication::applicationVersion());
    if (!SageNaverApiProbe::run(m_host, accessToken, tokenBody, measuredAt.date(), m_requestLimiter, isCanceled,
                                report)) {
        outError = mallErrorLine(mallAppError(SAGE_MALL_ERROR_CANCELED, mall()));
        return false;
    }
    outProbeFile.m_isSaved = report.save(m_probeDirectory, outProbeFile.m_fileName, outProbeFile.m_error);
    return true;
}

bool SageNaverConnectionChecker::saveCredentials(const QStringList& values, QString& outError) const
{
    SageMallFetchErrorDto saveError;
    if (!m_settingsRepository.saveCheckedConnection(
            mall(),
            {{SAGE_MALL_KEY_CLIENT_ID, values.at(static_cast<int>(SageNaverField::ClientId))},
             {SAGE_MALL_KEY_CLIENT_SECRET, values.at(static_cast<int>(SageNaverField::ClientSecret))}},
            saveError)) {
        outError = mallErrorLine(saveError);
        return false;
    }
    return true;
}

QString SageNaverConnectionChecker::ordersQuery(const QDate& payDate)
{
    const QString from = payDate.startOfDay(kstTimeZone()).toString(Qt::ISODateWithMs);
    return QString::fromLatin1(
        SageMallHttp::formBody({{SAGE_NAVER_QUERY_FROM, from},
                                {SAGE_NAVER_QUERY_RANGE_TYPE, SAGE_NAVER_RANGE_TYPE_PAYED},
                                {SAGE_NAVER_QUERY_PAGE_SIZE, QString::number(SAGE_NAVER_SINGLE_ROW_PAGE_SIZE)}}));
}

bool SageNaverConnectionChecker::buildTokenRequestBody(const QString& clientId, const QString& clientSecret,
                                                       QByteArray& outBody, QString& outError)
{
    const QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QByteArray signature;
    if (!clientSecretSign(clientId, clientSecret, timestamp, signature, outError)) {
        return false;
    }
    outBody = SageMallHttp::formBody({{SAGE_OAUTH_KEY_CLIENT_ID, clientId},
                                      {SAGE_NAVER_FORM_TIMESTAMP, timestamp},
                                      {SAGE_NAVER_FORM_CLIENT_SECRET_SIGN, QString::fromLatin1(signature)},
                                      {SAGE_OAUTH_KEY_GRANT_TYPE, SAGE_OAUTH_GRANT_CLIENT_CREDENTIALS},
                                      {SAGE_NAVER_FORM_TYPE, SAGE_NAVER_TOKEN_TYPE_SELF}});
    return true;
}

bool SageNaverConnectionChecker::requestAccessToken(const QString& host, const QString& clientId,
                                                    const QString& clientSecret, SageMallRequestLimiter& requestLimiter,
                                                    const std::function<bool()>& isCanceled, QByteArray& outTokenBody,
                                                    QString& outAccessToken, SageMallFetchErrorDto& outError)
{
    outError = SageMallFetchErrorDto{};
    QByteArray secretFormatCheckBody;
    if (!buildTokenRequestBody(clientId, clientSecret, secretFormatCheckBody, outError.m_cause)) {
        outError.m_serverResponseState = SageMallServerResponseState::NotApplicable;
        return false;
    }
    const SageMallHttpReply tokenReply = SageMallHttp::postForm(
        [&host]() { return QNetworkRequest(QUrl(host + SAGE_NAVER_TOKEN_PATH)); },
        [&clientId, &clientSecret]() {
            QByteArray body;
            QString secretFormatCheckedAboveError;
            return buildTokenRequestBody(clientId, clientSecret, body, secretFormatCheckedAboveError) ? body
                                                                                                      : QByteArray();
        },
        SageMall::Naver, requestLimiter, isCanceled);
    if (tokenReply.m_isCanceled) {
        outError = mallAppError(SAGE_MALL_ERROR_CANCELED, SageMall::Naver);
        return false;
    }
    if (tokenReply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::tokenFailureError(tokenReply);
        return false;
    }
    if (!SageMallHttp::readAccessToken(tokenReply, outAccessToken, outError)) {
        return false;
    }
    outTokenBody = tokenReply.m_body;
    return true;
}

bool SageNaverConnectionChecker::clientSecretSign(const QString& clientId, const QString& clientSecret,
                                                  const QString& timestamp, QByteArray& outSign, QString& outError)
{
    QString signatureHash;
    QString bcryptError;
    if (!SageBcrypt::hash(SAGE_NAVER_SIGN_PASSWORD_FORMAT.arg(clientId, timestamp).toUtf8(), clientSecret,
                          signatureHash, bcryptError)) {
        outError = SAGE_UI_MALL_CONNECT_BAD_SECRET_FORMAT;
        return false;
    }
    outSign = signatureHash.toUtf8().toBase64();
    return true;
}
