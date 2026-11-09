#include "infra/mall/SageNaverConnectionChecker.h"

#include "SageDefine.h"
#include "infra/mall/SageBcrypt.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QNetworkRequest>
#include <QString>
#include <QUrl>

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

bool SageNaverConnectionChecker::authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const
{
    Q_UNUSED(values)
    Q_UNUSED(outUrl)
    Q_UNUSED(outError)
    return false;
}

bool SageNaverConnectionChecker::check(const QStringList& values, QString& outError) const
{
    const QString& clientId = values.at(static_cast<int>(SageNaverField::ClientId));
    const QString& clientSecret = values.at(static_cast<int>(SageNaverField::ClientSecret));
    const QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch());
    QByteArray signature;
    if (!clientSecretSign(clientId, clientSecret, timestamp, signature, outError)) {
        return false;
    }
    const QByteArray body =
        SageMallHttp::formBody({{SAGE_OAUTH_KEY_CLIENT_ID, clientId},
                                {SAGE_NAVER_FORM_TIMESTAMP, timestamp},
                                {SAGE_NAVER_FORM_CLIENT_SECRET_SIGN, QString::fromLatin1(signature)},
                                {SAGE_OAUTH_KEY_GRANT_TYPE, SAGE_OAUTH_GRANT_CLIENT_CREDENTIALS},
                                {SAGE_NAVER_FORM_TYPE, SAGE_NAVER_TOKEN_TYPE_SELF}});
    const SageMallHttpReply tokenReply =
        SageMallHttp::postForm(QNetworkRequest(QUrl(SAGE_NAVER_API_HOST + SAGE_NAVER_TOKEN_PATH)), body);
    if (tokenReply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::failureMessage(tokenReply);
        return false;
    }
    QString accessToken;
    if (!SageMallHttp::readAccessToken(tokenReply, accessToken, outError)) {
        return false;
    }

    const QString from =
        QDate::currentDate().addDays(-SAGE_SALES_ONE_DAY).toString(Qt::ISODate) + SAGE_NAVER_DAY_START_SUFFIX;
    const QString query = SAGE_NAVER_CHECK_QUERY.arg(QString::fromLatin1(QUrl::toPercentEncoding(from)));
    QNetworkRequest ordersRequest(QUrl(SAGE_NAVER_API_HOST + SAGE_NAVER_ORDERS_PATH + SAGE_HTTP_QUERY_MARK + query));
    ordersRequest.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION, SAGE_MALL_BEARER_FORMAT.arg(accessToken).toUtf8());
    const SageMallHttpReply ordersReply = SageMallHttp::get(ordersRequest);
    if (ordersReply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::failureMessage(ordersReply);
        return false;
    }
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
