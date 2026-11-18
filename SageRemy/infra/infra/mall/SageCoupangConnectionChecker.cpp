#include "infra/mall/SageCoupangConnectionChecker.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "infra/mall/SageCoupangApiProbe.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallErrorDetail.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallJsonValue.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDate>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QMessageAuthenticationCode>
#include <QNetworkRequest>
#include <QString>
#include <QTimeZone>
#include <QUrl>

#include <functional>
#include <utility>

SageCoupangConnectionChecker::SageCoupangConnectionChecker(const QString& host, const QString& probeDirectory,
                                                           SageMallRequestLimiter& requestLimiter,
                                                           SageMallRequestLimiter& rocketGrowthRequestLimiter,
                                                           const SageMallSettingsRepository& settingsRepository)
    : m_host(host)
    , m_probeDirectory(probeDirectory)
    , m_requestLimiter(requestLimiter)
    , m_rocketGrowthRequestLimiter(rocketGrowthRequestLimiter)
    , m_settingsRepository(settingsRepository)
{
}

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

SageMallSavedConnectionDto SageCoupangConnectionChecker::savedConnection() const
{
    return m_settingsRepository.savedConnection(mall(), fields());
}

bool SageCoupangConnectionChecker::authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const
{
    Q_UNUSED(values)
    Q_UNUSED(outUrl)
    Q_UNUSED(outError)
    return false;
}

bool SageCoupangConnectionChecker::check(const QStringList& enteredValues, const std::function<bool()>& isCanceled,
                                         SageMallProbeFileDto& outProbeFile,
                                         SageMallCredentialsSaveDto& outCredentialsSave, QString& outError) const
{
    const QStringList values = m_settingsRepository.connectionValues(mall(), fields(), enteredValues);
    const SageCoupangCredentials credentials{values.at(static_cast<int>(SageCoupangField::VendorId)),
                                             values.at(static_cast<int>(SageCoupangField::AccessKey)),
                                             values.at(static_cast<int>(SageCoupangField::SecretKey))};
    const QString path = ordersPath(credentials.m_vendorId);
    const QString query = ordersQuery(currentKstDateTime().date().addDays(-SAGE_SALES_ONE_DAY));

    const SageMallHttpReply reply = SageMallHttp::get(
        [this, &credentials, &path, &query]() { return signedRequest(m_host, credentials, path, query); }, mall(),
        m_requestLimiter, isCanceled);
    if (reply.m_isCanceled) {
        outError = mallErrorLine(mallAppError(SAGE_MALL_ERROR_CANCELED, mall()));
        return false;
    }
    if (reply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::failureMessage(reply);
        return false;
    }
    if (!readOrdersResponse(reply.m_body, outError)) {
        return false;
    }

    outCredentialsSave.m_isSaved = saveCredentials(values, outCredentialsSave.m_error);

    const QDateTime measuredAt = currentKstDateTime();
    SageMallProbeReport report(mall(), measuredAt, QCoreApplication::applicationVersion());
    if (!SageCoupangApiProbe::run(m_host, credentials, measuredAt.date(), m_requestLimiter,
                                  m_rocketGrowthRequestLimiter, isCanceled, report)) {
        outError = mallErrorLine(mallAppError(SAGE_MALL_ERROR_CANCELED, mall()));
        return false;
    }
    outProbeFile.m_isSaved = report.save(m_probeDirectory, outProbeFile.m_fileName, outProbeFile.m_error);
    return true;
}

bool SageCoupangConnectionChecker::saveCredentials(const QStringList& values, QString& outError) const
{
    SageMallFetchErrorDto saveError;
    if (!m_settingsRepository.saveCheckedConnection(
            mall(),
            {{SAGE_MALL_KEY_VENDOR_ID, values.at(static_cast<int>(SageCoupangField::VendorId))},
             {SAGE_MALL_KEY_ACCESS_KEY, values.at(static_cast<int>(SageCoupangField::AccessKey))},
             {SAGE_MALL_KEY_SECRET_KEY, values.at(static_cast<int>(SageCoupangField::SecretKey))}},
            saveError)) {
        outError = mallErrorLine(saveError);
        return false;
    }
    return true;
}

QString SageCoupangConnectionChecker::ordersPath(const QString& vendorId)
{
    return SAGE_COUPANG_ORDERSHEETS_PATH.arg(vendorId);
}

QString SageCoupangConnectionChecker::rocketGrowthOrdersPath(const QString& vendorId)
{
    return SAGE_COUPANG_RG_ORDERS_PATH.arg(vendorId);
}

QString SageCoupangConnectionChecker::ordersQuery(const QDate& createdDate)
{
    const QString day = createdDate.startOfDay(kstTimeZone()).toString(SAGE_COUPANG_CREATED_AT_DATE_FORMAT);
    return QString::fromLatin1(SageMallHttp::formBody(
        {{SAGE_COUPANG_QUERY_CREATED_AT_FROM, day},
         {SAGE_COUPANG_QUERY_CREATED_AT_TO, day},
         {SAGE_COUPANG_QUERY_STATUS, SAGE_COUPANG_STATUS_ACCEPT},
         {SAGE_COUPANG_QUERY_MAX_PER_PAGE, QString::number(SAGE_COUPANG_SINGLE_ROW_PAGE_SIZE)}}));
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

SageCoupangSignedRequestParts
SageCoupangConnectionChecker::signedRequestParts(const QString& host, const SageCoupangCredentials& credentials,
                                                 const QString& path, const QString& query)
{
    const QString signedDate = QDateTime::currentDateTimeUtc().toString(SAGE_COUPANG_SIGNED_DATE_FORMAT);
    return {QUrl(host + path + SAGE_HTTP_QUERY_MARK + query),
            {{QByteArray(SAGE_HTTP_HEADER_AUTHORIZATION),
              authorization(credentials.m_accessKey, credentials.m_secretKey, signedDate, path, query)},
             {QByteArray(SAGE_HTTP_HEADER_CONTENT_TYPE), QByteArray(SAGE_COUPANG_CONTENT_TYPE)},
             {QByteArray(SAGE_COUPANG_HEADER_REQUESTED_BY), credentials.m_vendorId.toUtf8()}}};
}

QNetworkRequest SageCoupangConnectionChecker::signedRequest(const QString& host,
                                                            const SageCoupangCredentials& credentials,
                                                            const QString& path, const QString& query)
{
    const SageCoupangSignedRequestParts parts = signedRequestParts(host, credentials, path, query);
    QNetworkRequest request(parts.m_url);
    for (const std::pair<QByteArray, QByteArray>& header : parts.m_headers) {
        request.setRawHeader(header.first, header.second);
    }
    return request;
}

QNetworkRequest SageCoupangConnectionChecker::rocketGrowthRequest(const QString& host,
                                                                  const SageCoupangCredentials& credentials,
                                                                  const QString& path, const QString& query)
{
    QNetworkRequest request = signedRequest(host, credentials, path, query);
    request.setRawHeader(QByteArray(SAGE_COUPANG_HEADER_MARKET), QByteArray(SAGE_COUPANG_MARKET_KOREA));
    return request;
}

bool SageCoupangConnectionChecker::isSuccessResponseCode(const QJsonValue& code)
{
    if (code.isUndefined()) {
        return true;
    }
    if (code.isDouble()) {
        return code.toDouble() == SAGE_COUPANG_SUCCESS_CODE;
    }
    return code.isString() && code.toString() == QString::number(SAGE_COUPANG_SUCCESS_CODE);
}

bool SageCoupangConnectionChecker::readOrdersResponse(const QByteArray& body, QString& outError)
{
    const QString bodyDetail = SAGE_MALL_ERROR_BODY_DETAIL_FORMAT.arg(SageMallHttp::serverResponsePreview(body));
    const QJsonDocument document = QJsonDocument::fromJson(body);
    const QJsonValue code = document.object().value(SAGE_COUPANG_KEY_CODE);
    if (document.isObject() && !isSuccessResponseCode(code)) {
        outError = SageSalesFormatter::joinedErrorText(
            SAGE_COUPANG_ERROR_RESPONSE_CODE,
            SageSalesFormatter::joinedErrorText(
                SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_COUPANG_KEY_CODE, mallJsonValueText(code)),
                bodyDetail));
        return false;
    }
    if (!document.isObject() || !document.object().value(SAGE_COUPANG_KEY_DATA).isArray()) {
        outError = SageSalesFormatter::joinedErrorText(SAGE_COUPANG_ERROR_ORDERS_RESPONSE, bodyDetail);
        return false;
    }
    return true;
}
