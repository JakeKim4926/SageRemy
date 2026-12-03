#include "infra/mall/SageNaverMallSalesSource.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDataCheckLog.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallErrorDetail.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"
#include "infra/mall/SageNaverConnectionChecker.h"

#include <QDeadlineTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QMutexLocker>
#include <QNetworkRequest>
#include <QTime>
#include <QTimeZone>
#include <QUrl>
#include <QVariant>

#include <chrono>
#include <optional>

namespace {

bool readAmount(const QJsonObject& productOrder, const QString& key, double& outAmount, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = productOrder.value(key);
    if (!value.isDouble()) {
        outError = mallResponseValueError(
            SAGE_NAVER_ERROR_AMOUNT, SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(key, value.toVariant().toString()));
        return false;
    }
    outAmount = value.toDouble();
    return true;
}

bool addProductOrder(const QJsonObject& productOrder, QSet<QString>& seenPackageNumbers, SageSalesBinDto& bin,
                     SageMallFetchErrorDto& outError)
{
    double initialPaymentAmount = SAGE_SALES_EMPTY_VALUE;
    double remainPaymentAmount = SAGE_SALES_EMPTY_VALUE;
    if (!readAmount(productOrder, SAGE_NAVER_KEY_INITIAL_PAYMENT_AMOUNT, initialPaymentAmount, outError) ||
        !readAmount(productOrder, SAGE_NAVER_KEY_REMAIN_PAYMENT_AMOUNT, remainPaymentAmount, outError)) {
        return false;
    }
    bin.m_productOrders += SAGE_MALL_ONE_PRODUCT_ORDER;
    bin.m_paidProductAmount += initialPaymentAmount;
    bin.m_refundedProductAmount += initialPaymentAmount - remainPaymentAmount;
    if (initialPaymentAmount > SAGE_SALES_EMPTY_VALUE && remainPaymentAmount == SAGE_SALES_EMPTY_VALUE) {
        bin.m_refundedProductOrders += SAGE_MALL_ONE_PRODUCT_ORDER;
    }

    if (productOrder.value(SAGE_NAVER_KEY_SHIPPING_FEE_TYPE).toString() == SAGE_NAVER_SHIPPING_FEE_TYPE_COLLECT) {
        return true;
    }
    const QString packageNumber = productOrder.value(SAGE_NAVER_KEY_PACKAGE_NUMBER).toVariant().toString();
    if (!packageNumber.isEmpty() && seenPackageNumbers.contains(packageNumber)) {
        return true;
    }
    double deliveryFee = SAGE_SALES_EMPTY_VALUE;
    double sectionDeliveryFee = SAGE_SALES_EMPTY_VALUE;
    double deliveryDiscount = SAGE_SALES_EMPTY_VALUE;
    if (!readAmount(productOrder, SAGE_NAVER_KEY_DELIVERY_FEE_AMOUNT, deliveryFee, outError) ||
        !readAmount(productOrder, SAGE_NAVER_KEY_SECTION_DELIVERY_FEE, sectionDeliveryFee, outError) ||
        !readAmount(productOrder, SAGE_NAVER_KEY_DELIVERY_DISCOUNT_AMOUNT, deliveryDiscount, outError)) {
        return false;
    }
    if (!packageNumber.isEmpty()) {
        seenPackageNumbers.insert(packageNumber);
    }
    bin.m_shippingFee += deliveryFee + sectionDeliveryFee - deliveryDiscount;
    return true;
}

QString paymentDateText(const QJsonObject& content)
{
    return content.value(SAGE_NAVER_KEY_ORDER).toObject().value(SAGE_NAVER_KEY_PAYMENT_DATE).toString();
}

bool readPaidAt(const QJsonObject& content, QDateTime& outPaidAt, SageMallFetchErrorDto& outError)
{
    const QString paymentDate = paymentDateText(content);
    const QDateTime paidAt = QDateTime::fromString(paymentDate, Qt::ISODateWithMs);
    if (!paidAt.isValid() || paidAt.timeSpec() == Qt::LocalTime) {
        outError =
            mallResponseValueError(SAGE_NAVER_ERROR_PAYMENT_DATE, SAGE_MALL_ERROR_VALUE_DETAIL_FORMAT.arg(paymentDate));
        return false;
    }
    outPaidAt = paidAt;
    return true;
}

}

SageNaverMallSalesSource::SageNaverMallSalesSource(const QString& host, SageMallRequestLimiter& requestLimiter,
                                                   const SageMallSettingsRepository& settingsRepository,
                                                   const SageMallDataCheckLog& dataCheckLog)
    : m_host(host)
    , m_requestLimiter(requestLimiter)
    , m_settingsRepository(settingsRepository)
    , m_dataCheckLog(dataCheckLog)
{
}

bool SageNaverMallSalesSource::canProvideVisitors() const
{
    return false;
}

bool SageNaverMallSalesSource::canDeductAllRefunds() const
{
    return true;
}

bool SageNaverMallSalesSource::fetchHourlySales(const SageHourlySalesRequest& request,
                                                const std::function<bool()>& isCanceled,
                                                QList<SageSalesDayDto>& outDays, SageMallFetchErrorDto& outError) const
{
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    const bool isFetched = fetchDays(request, isCanceled, outDays, dataCheckNotes, outError);
    m_dataCheckLog.append(SageMall::Naver, dataCheckNotes);
    return isFetched;
}

bool SageNaverMallSalesSource::fetchDays(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                                         QList<SageSalesDayDto>& outDays,
                                         QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                         SageMallFetchErrorDto& outError) const
{
    outError = SageMallFetchErrorDto{};
    if (!request.m_until.isValid()) {
        outError = mallAppError(SAGE_MALL_ERROR_UNTIL_INVALID, SageMall::Naver);
        return false;
    }
    SageNaverAccessToken accessToken;
    if (!acquireAccessToken(isCanceled, accessToken, outError)) {
        return false;
    }
    QSet<QString> seenPackageNumbers;
    QList<SageSalesDayDto> days;
    for (QDate date = request.m_firstDate; date <= request.m_lastDate; date = date.addDays(SAGE_SALES_ONE_DAY)) {
        const QDateTime windowEnd = dayWindowEnd(date, request.m_until);
        SageSalesDayDto day;
        if (!fetchDay(accessToken, date, windowEnd, isCanceled, seenPackageNumbers, day, dataCheckNotes, outError)) {
            return false;
        }
        days.append(day);
    }
    outDays = days;
    return true;
}

QString SageNaverMallSalesSource::ordersQuery(const QDateTime& from, const QDateTime& to, int page)
{
    const QTimeZone kstZone = kstTimeZone();
    return QString::fromLatin1(
        SageMallHttp::formBody({{SAGE_NAVER_QUERY_FROM, from.toTimeZone(kstZone).toString(Qt::ISODateWithMs)},
                                {SAGE_NAVER_QUERY_TO, to.toTimeZone(kstZone).toString(Qt::ISODateWithMs)},
                                {SAGE_NAVER_QUERY_RANGE_TYPE, SAGE_NAVER_RANGE_TYPE_PAYED},
                                {SAGE_NAVER_QUERY_PAGE_SIZE, QString::number(SAGE_NAVER_ORDERS_PAGE_SIZE)},
                                {SAGE_NAVER_QUERY_PAGE, QString::number(page)}}));
}

bool SageNaverMallSalesSource::addProductOrders(const QByteArray& body, const QDateTime& windowStart,
                                                const QDateTime& windowEnd, QSet<QString>& seenPackageNumbers,
                                                QList<SageSalesBinDto>& hourBins, bool& outHasNext,
                                                QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                                SageMallFetchErrorDto& outError)
{
    const QJsonValue dataValue = QJsonDocument::fromJson(body).object().value(SAGE_NAVER_KEY_DATA);
    const QJsonValue contentsValue = dataValue.toObject().value(SAGE_NAVER_KEY_CONTENTS);
    const QJsonValue paginationValue = dataValue.toObject().value(SAGE_NAVER_KEY_PAGINATION);
    if (!dataValue.isObject() || !contentsValue.isArray() || !paginationValue.isObject()) {
        outError = SageMallHttp::responseError(SAGE_NAVER_ERROR_ORDERS_RESPONSE, QString(), body);
        return false;
    }
    const QJsonArray contents = contentsValue.toArray();
    const QTimeZone kstZone = kstTimeZone();
    for (qsizetype index = SAGE_FIRST_INDEX; index < contents.size(); ++index) {
        const QJsonObject content = contents.at(index).toObject().value(SAGE_NAVER_KEY_CONTENT).toObject();
        const QJsonObject productOrder = content.value(SAGE_NAVER_KEY_PRODUCT_ORDER).toObject();
        QDateTime paidAt;
        if (!readPaidAt(content, paidAt, outError)) {
            return false;
        }
        if (paidAt < windowStart || paidAt > windowEnd) {
            SageMallDataCheckNoteDto note =
                mallDataCheckNote(SAGE_NAVER_CHECK_PAYMENT_DATE_OUTSIDE_WINDOW,
                                  mallDataCheckValues({{SAGE_NAVER_KEY_PAYMENT_DATE, paymentDateText(content)}}));
            note.m_subject = SAGE_NAVER_DATA_CHECK_SUBJECT_FORMAT.arg(
                productOrder.value(SAGE_NAVER_KEY_PRODUCT_ORDER_ID).toVariant().toString());
            dataCheckNotes.append(note);
            continue;
        }
        const int paidHour = paidAt.toTimeZone(kstZone).time().hour();
        if (!addProductOrder(productOrder, seenPackageNumbers, hourBins[paidHour], outError)) {
            return false;
        }
    }
    outHasNext = paginationValue.toObject().value(SAGE_NAVER_KEY_HAS_NEXT).toBool();
    return true;
}

std::optional<qint64> SageNaverMallSalesSource::accessTokenReuseMs(const QByteArray& tokenBody)
{
    const QJsonValue expiresInValue = QJsonDocument::fromJson(tokenBody).object().value(SAGE_NAVER_KEY_EXPIRES_IN);
    const std::chrono::seconds expiresIn(expiresInValue.toInteger());
    const std::chrono::seconds margin(SAGE_NAVER_ACCESS_TOKEN_EXPIRY_MARGIN_SECONDS);
    const std::chrono::seconds largestReuseDuration =
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::milliseconds::max());
    if (expiresIn <= margin || expiresIn - margin > largestReuseDuration) {
        return std::nullopt;
    }
    return std::chrono::milliseconds(expiresIn - margin).count();
}

bool SageNaverMallSalesSource::readCredentials(QString& outClientId, QString& outClientSecret,
                                               SageMallFetchErrorDto& outError) const
{
    const std::optional<QString> clientId = m_settingsRepository.credential(SageMall::Naver, SAGE_MALL_KEY_CLIENT_ID);
    const std::optional<QString> clientSecret =
        m_settingsRepository.credential(SageMall::Naver, SAGE_MALL_KEY_CLIENT_SECRET);
    if (!clientId.has_value() || !clientSecret.has_value()) {
        outError = mallAppError(SAGE_MALL_ERROR_UNLINKED, SageMall::Naver);
        return false;
    }
    outClientId = clientId.value();
    outClientSecret = clientSecret.value();
    return true;
}

bool SageNaverMallSalesSource::acquireAccessToken(const std::function<bool()>& isCanceled,
                                                  SageNaverAccessToken& outAccessToken,
                                                  SageMallFetchErrorDto& outError) const
{
    QString clientId;
    QString clientSecret;
    if (!readCredentials(clientId, clientSecret, outError)) {
        return false;
    }
    const std::optional<QString> rememberedToken = rememberedAccessToken(clientId, clientSecret);
    if (rememberedToken.has_value()) {
        outAccessToken.m_value = rememberedToken.value();
        outAccessToken.m_isReused = true;
        return true;
    }
    return requestAccessToken(clientId, clientSecret, isCanceled, outAccessToken, outError);
}

bool SageNaverMallSalesSource::renewAccessToken(const std::function<bool()>& isCanceled,
                                                SageNaverAccessToken& accessToken,
                                                SageMallFetchErrorDto& outError) const
{
    forgetAccessToken(accessToken.m_value);
    QString clientId;
    QString clientSecret;
    if (!readCredentials(clientId, clientSecret, outError)) {
        return false;
    }
    return requestAccessToken(clientId, clientSecret, isCanceled, accessToken, outError);
}

bool SageNaverMallSalesSource::requestAccessToken(const QString& clientId, const QString& clientSecret,
                                                  const std::function<bool()>& isCanceled,
                                                  SageNaverAccessToken& outAccessToken,
                                                  SageMallFetchErrorDto& outError) const
{
    QByteArray tokenBody;
    QString accessToken;
    if (!SageNaverConnectionChecker::requestAccessToken(m_host, clientId, clientSecret, m_requestLimiter, isCanceled,
                                                        tokenBody, accessToken, outError)) {
        return false;
    }
    const std::optional<qint64> reuseMs = accessTokenReuseMs(tokenBody);
    if (reuseMs.has_value()) {
        rememberAccessToken(accessToken, clientId, clientSecret, reuseMs.value());
    }
    outAccessToken.m_value = accessToken;
    outAccessToken.m_isReused = false;
    return true;
}

std::optional<QString> SageNaverMallSalesSource::rememberedAccessToken(const QString& clientId,
                                                                       const QString& clientSecret) const
{
    const QMutexLocker locker(&m_rememberedAccessTokenMutex);
    if (m_rememberedAccessToken.isEmpty() || m_rememberedAccessTokenDeadline.hasExpired() ||
        m_rememberedClientId != clientId || m_rememberedClientSecret != clientSecret) {
        return std::nullopt;
    }
    return m_rememberedAccessToken;
}

void SageNaverMallSalesSource::rememberAccessToken(const QString& accessToken, const QString& clientId,
                                                   const QString& clientSecret, qint64 reuseMs) const
{
    const QMutexLocker locker(&m_rememberedAccessTokenMutex);
    m_rememberedAccessToken = accessToken;
    m_rememberedClientId = clientId;
    m_rememberedClientSecret = clientSecret;
    m_rememberedAccessTokenDeadline = QDeadlineTimer(reuseMs, Qt::PreciseTimer);
}

void SageNaverMallSalesSource::forgetAccessToken(const QString& rejectedAccessToken) const
{
    const QMutexLocker locker(&m_rememberedAccessTokenMutex);
    if (m_rememberedAccessToken == rejectedAccessToken) {
        m_rememberedAccessToken.clear();
    }
}

SageMallHttpReply SageNaverMallSalesSource::requestOrdersPage(const QString& accessToken, const QString& query,
                                                              const std::function<bool()>& isCanceled) const
{
    return SageMallHttp::get(
        [this, &query, &accessToken]() {
            QNetworkRequest request(QUrl(m_host + SAGE_NAVER_ORDERS_PATH + SAGE_HTTP_QUERY_MARK + query));
            request.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION, SAGE_MALL_BEARER_FORMAT.arg(accessToken).toUtf8());
            return request;
        },
        SageMall::Naver, m_requestLimiter, isCanceled);
}

bool SageNaverMallSalesSource::fetchDay(SageNaverAccessToken& accessToken, const QDate& date,
                                        const QDateTime& windowEnd, const std::function<bool()>& isCanceled,
                                        QSet<QString>& seenPackageNumbers, SageSalesDayDto& outDay,
                                        QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                        SageMallFetchErrorDto& outError) const
{
    SageSalesDayDto day = emptySalesDay(date);
    const QDateTime windowStart = date.startOfDay(kstTimeZone());
    bool hasNext = windowEnd >= windowStart;
    for (int page = SAGE_NAVER_ORDERS_FIRST_PAGE; hasNext; ++page) {
        const QString query = ordersQuery(windowStart, windowEnd, page);
        SageMallHttpReply reply = requestOrdersPage(accessToken.m_value, query, isCanceled);
        if (reply.m_status == SAGE_HTTP_UNAUTHORIZED && accessToken.m_isReused) {
            if (!renewAccessToken(isCanceled, accessToken, outError)) {
                return false;
            }
            reply = requestOrdersPage(accessToken.m_value, query, isCanceled);
        }
        if (reply.m_isCanceled) {
            outError = mallAppError(SAGE_MALL_ERROR_CANCELED, SageMall::Naver);
            return false;
        }
        if (reply.m_status != SAGE_HTTP_OK) {
            outError = SageMallHttp::failureError(reply);
            return false;
        }
        if (!addProductOrders(reply.m_body, windowStart, windowEnd, seenPackageNumbers, day.m_hourBins, hasNext,
                              dataCheckNotes, outError)) {
            SageMallHttp::resolveResponseValueError(outError, reply.m_body);
            return false;
        }
    }
    outDay = day;
    return true;
}
