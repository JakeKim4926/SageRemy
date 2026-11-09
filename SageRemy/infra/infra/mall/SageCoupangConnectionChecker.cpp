#include "infra/mall/SageCoupangConnectionChecker.h"

#include "SageDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QDate>
#include <QDateTime>
#include <QMessageAuthenticationCode>
#include <QNetworkRequest>
#include <QString>
#include <QUrl>

SageMall SageCoupangConnectionChecker::mall() const
{
    return SageMall::Coupang;
}

QString SageCoupangConnectionChecker::title() const
{
    return SAGE_UI_MALL_CONNECT_COUPANG_TITLE;
}

QList<SageMallConnectionField> SageCoupangConnectionChecker::fields() const
{
    return {{SAGE_UI_MALL_CONNECT_FIELD_VENDOR_ID, false},
            {SAGE_UI_MALL_CONNECT_FIELD_ACCESS_KEY, false},
            {SAGE_UI_MALL_CONNECT_FIELD_SECRET_KEY, true}};
}

bool SageCoupangConnectionChecker::hasAuthorizationStep() const
{
    return false;
}

bool SageCoupangConnectionChecker::authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const
{
    Q_UNUSED(values)
    Q_UNUSED(outUrl)
    Q_UNUSED(outError)
    return false;
}

bool SageCoupangConnectionChecker::check(const QStringList& values, QString& outError) const
{
    const QString& vendorId = values.at(static_cast<int>(SageCoupangField::VendorId));
    const QString& accessKey = values.at(static_cast<int>(SageCoupangField::AccessKey));
    const QString& secretKey = values.at(static_cast<int>(SageCoupangField::SecretKey));
    const QString path = ordersPath(vendorId);
    const QString query = ordersQuery(QDate::currentDate().addDays(-SAGE_SALES_ONE_DAY));
    const QString signedDate = QDateTime::currentDateTimeUtc().toString(SAGE_COUPANG_SIGNED_DATE_FORMAT);

    QNetworkRequest request(QUrl(SAGE_COUPANG_API_HOST + path + SAGE_HTTP_QUERY_MARK + query));
    request.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION, authorization(accessKey, secretKey, signedDate, path, query));
    request.setRawHeader(SAGE_HTTP_HEADER_CONTENT_TYPE, SAGE_COUPANG_CONTENT_TYPE);
    request.setRawHeader(SAGE_COUPANG_HEADER_REQUESTED_BY, vendorId.toUtf8());

    const SageMallHttpReply reply = SageMallHttp::get(request);
    if (reply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::failureMessage(reply);
        return false;
    }
    return true;
}

QString SageCoupangConnectionChecker::ordersPath(const QString& vendorId)
{
    return SAGE_COUPANG_ORDERSHEETS_PATH.arg(vendorId);
}

QString SageCoupangConnectionChecker::ordersQuery(const QDate& createdDate)
{
    return SAGE_COUPANG_CHECK_QUERY.arg(createdDate.toString(Qt::ISODate));
}

QString SageCoupangConnectionChecker::signedMessage(const QString& signedDate, const QString& path,
                                                    const QString& query)
{
    return signedDate + SAGE_COUPANG_METHOD_GET + path + query;
}

QByteArray SageCoupangConnectionChecker::authorization(const QString& accessKey, const QString& secretKey,
                                                       const QString& signedDate, const QString& path,
                                                       const QString& query)
{
    const QByteArray signature = QMessageAuthenticationCode::hash(signedMessage(signedDate, path, query).toUtf8(),
                                                                  secretKey.toUtf8(), QCryptographicHash::Sha256)
                                     .toHex();
    return SAGE_COUPANG_AUTHORIZATION_FORMAT.arg(accessKey, signedDate, QString::fromLatin1(signature)).toUtf8();
}
