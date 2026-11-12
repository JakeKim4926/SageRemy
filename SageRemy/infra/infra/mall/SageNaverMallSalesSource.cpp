#include "infra/mall/SageNaverMallSalesSource.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"
#include "infra/mall/SageNaverConnectionChecker.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QNetworkRequest>
#include <QTime>
#include <QTimeZone>
#include <QUrl>
#include <QVariant>

#include <algorithm>
#include <optional>

namespace {

bool readAmount(const QJsonObject& productOrder, const QString& key, double& outAmount, QString& outError)
{
    const QJsonValue value = productOrder.value(key);
    if (!value.isDouble()) {
        outError = SAGE_NAVER_ERROR_AMOUNT.arg(key, value.toVariant().toString());
        return false;
    }
    outAmount = value.toDouble();
    return true;
}

bool addProductOrder(const QJsonObject& productOrder, QSet<QString>& seenPackageNumbers, SageSalesBinDto& bin,
                     QString& outError)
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

bool readPaidAt(const QJsonObject& content, const QDateTime& windowStart, const QDateTime& windowEnd,
                QDateTime& outPaidAt, QString& outError)
{
    const QString paymentDate =
        content.value(SAGE_NAVER_KEY_ORDER).toObject().value(SAGE_NAVER_KEY_PAYMENT_DATE).toString();
    const QDateTime paidAt = QDateTime::fromString(paymentDate, Qt::ISODateWithMs);
    if (!paidAt.isValid() || paidAt.timeSpec() == Qt::LocalTime || paidAt < windowStart || paidAt > windowEnd) {
        outError = SAGE_NAVER_ERROR_PAYMENT_DATE.arg(paymentDate);
        return false;
    }
    outPaidAt = paidAt;
    return true;
}

QList<SageSalesBinDto> dayBins(const QList<SageSalesDayDto>& days, const QDate& firstDate, const QDate& lastDate)
{
    QList<SageSalesBinDto> bins;
    for (const SageSalesDayDto& day : days) {
        if (day.m_date >= firstDate && day.m_date <= lastDate) {
            bins.append(daySum(day));
        }
    }
    return bins;
}

}

SageNaverMallSalesSource::SageNaverMallSalesSource(const QString& host, SageMallRequestLimiter& requestLimiter,
                                                   const SageMallSettingsRepository& settingsRepository,
                                                   const std::function<QDateTime()>& currentDateTime)
    : m_host(host)
    , m_requestLimiter(requestLimiter)
    , m_settingsRepository(settingsRepository)
    , m_currentDateTime(currentDateTime)
{
}

bool SageNaverMallSalesSource::fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                                              SageMallSalesDto& outSales, QString& outError) const
{
    const SageSalesPeriodRange& range = request.m_range;
    SageMallSalesDto sales;
    sales.m_mall = request.m_mall;
    sales.m_isVisitorsProvided = false;

    if (range.binUnit() == SageSalesBinUnit::Day) {
        SageHourlySalesRequest hourlyRequest;
        hourlyRequest.m_mall = request.m_mall;
        hourlyRequest.m_firstDate = range.previousFirstDate();
        hourlyRequest.m_lastDate = range.lastDate();
        QList<SageSalesDayDto> days;
        if (!fetchHourlySales(hourlyRequest, isCanceled, days, outError)) {
            return false;
        }
        sales.m_currentBins = dayBins(days, range.firstDate(), range.lastDate());
        sales.m_previousBins = dayBins(days, range.previousFirstDate(), range.previousLastDate());
        outSales = sales;
        return true;
    }

    QString accessToken;
    if (!requestAccessToken(isCanceled, accessToken, outError)) {
        return false;
    }
    const QDateTime now = m_currentDateTime();
    QSet<QString> seenPackageNumbers;
    const QDateTime previousWindowEnd = dayWindowEnd(range.previousFirstDate(), now);
    const QDateTime currentWindowEnd = dayWindowEnd(range.firstDate(), now);
    SageSalesDayDto previousDay;
    if (!fetchDay(accessToken, range.previousFirstDate(),
                  comparisonWindowEnd(range, previousWindowEnd, currentWindowEnd), isCanceled, seenPackageNumbers,
                  previousDay, outError)) {
        return false;
    }
    SageSalesDayDto currentDay;
    if (!fetchDay(accessToken, range.firstDate(), currentWindowEnd, isCanceled, seenPackageNumbers, currentDay,
                  outError)) {
        return false;
    }
    sales.m_currentBins = todayHourBins(currentDay.m_hourBins, range);
    sales.m_previousBins = todayHourBins(previousDay.m_hourBins, range);
    outSales = sales;
    return true;
}

bool SageNaverMallSalesSource::fetchHourlySales(const SageHourlySalesRequest& request,
                                                const std::function<bool()>& isCanceled,
                                                QList<SageSalesDayDto>& outDays, QString& outError) const
{
    QString accessToken;
    if (!requestAccessToken(isCanceled, accessToken, outError)) {
        return false;
    }
    const QDateTime now = m_currentDateTime();
    QSet<QString> seenPackageNumbers;
    QList<SageSalesDayDto> days;
    for (QDate date = request.m_firstDate; date <= request.m_lastDate; date = date.addDays(SAGE_SALES_ONE_DAY)) {
        const QDateTime windowEnd = dayWindowEnd(date, now);
        SageSalesDayDto day;
        if (!fetchDay(accessToken, date, windowEnd, isCanceled, seenPackageNumbers, day, outError)) {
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

QDateTime SageNaverMallSalesSource::dayWindowEnd(const QDate& date, const QDateTime& now)
{
    const QTimeZone kstZone = kstTimeZone();
    const QDateTime dayEnd = date.endOfDay(kstZone);
    const QDateTime settledNow = now.toTimeZone(kstZone).addSecs(-SAGE_NAVER_ORDERS_END_MARGIN_SECONDS);
    return std::min(dayEnd, settledNow);
}

QDateTime SageNaverMallSalesSource::comparisonWindowEnd(const SageSalesPeriodRange& range,
                                                        const QDateTime& previousDayWindowEnd,
                                                        const QDateTime& currentDayWindowEnd)
{
    if (!range.isEndCurrentTime()) {
        return previousDayWindowEnd;
    }
    return currentDayWindowEnd.addDays(-SAGE_SALES_ONE_DAY);
}

QList<SageSalesBinDto> SageNaverMallSalesSource::todayHourBins(const QList<SageSalesBinDto>& dayHourBins,
                                                               const SageSalesPeriodRange& range)
{
    const QTime endTime = range.endTime();
    const int lastHour = range.isEndCurrentTime() ? endTime.hour() : endTime.hour() - SAGE_SALES_ONE_HOUR;
    QList<SageSalesBinDto> bins;
    for (int hour = range.startTime().hour(); hour <= lastHour; ++hour) {
        bins.append(dayHourBins.at(hour));
    }
    return bins;
}

bool SageNaverMallSalesSource::addProductOrders(const QByteArray& body, const QDateTime& windowStart,
                                                const QDateTime& windowEnd, QSet<QString>& seenPackageNumbers,
                                                QList<SageSalesBinDto>& hourBins, bool& outHasNext, QString& outError)
{
    const QJsonValue dataValue = QJsonDocument::fromJson(body).object().value(SAGE_NAVER_KEY_DATA);
    const QJsonValue contentsValue = dataValue.toObject().value(SAGE_NAVER_KEY_CONTENTS);
    const QJsonValue paginationValue = dataValue.toObject().value(SAGE_NAVER_KEY_PAGINATION);
    if (!dataValue.isObject() || !contentsValue.isArray() || !paginationValue.isObject()) {
        outError =
            SAGE_NAVER_ERROR_ORDERS_RESPONSE.arg(QString::fromUtf8(body).left(SAGE_MALL_CONNECTION_BODY_PREVIEW));
        return false;
    }
    const QJsonArray contents = contentsValue.toArray();
    const QTimeZone kstZone = kstTimeZone();
    for (qsizetype index = SAGE_FIRST_INDEX; index < contents.size(); ++index) {
        const QJsonObject content = contents.at(index).toObject().value(SAGE_NAVER_KEY_CONTENT).toObject();
        QDateTime paidAt;
        if (!readPaidAt(content, windowStart, windowEnd, paidAt, outError)) {
            return false;
        }
        const int paidHour = paidAt.toTimeZone(kstZone).time().hour();
        if (!addProductOrder(content.value(SAGE_NAVER_KEY_PRODUCT_ORDER).toObject(), seenPackageNumbers,
                             hourBins[paidHour], outError)) {
            return false;
        }
    }
    outHasNext = paginationValue.toObject().value(SAGE_NAVER_KEY_HAS_NEXT).toBool();
    return true;
}

bool SageNaverMallSalesSource::requestAccessToken(const std::function<bool()>& isCanceled, QString& outAccessToken,
                                                  QString& outError) const
{
    const std::optional<QString> clientId = m_settingsRepository.credential(SageMall::Naver, SAGE_MALL_KEY_CLIENT_ID);
    const std::optional<QString> clientSecret =
        m_settingsRepository.credential(SageMall::Naver, SAGE_MALL_KEY_CLIENT_SECRET);
    if (!clientId.has_value() || !clientSecret.has_value()) {
        outError = SAGE_MALL_ERROR_UNLINKED.arg(mallSectionName(SageMall::Naver));
        return false;
    }
    QByteArray tokenBody;
    return SageNaverConnectionChecker::requestAccessToken(m_host, clientId.value(), clientSecret.value(),
                                                          m_requestLimiter, isCanceled, tokenBody, outAccessToken,
                                                          outError);
}

bool SageNaverMallSalesSource::fetchDay(const QString& accessToken, const QDate& date, const QDateTime& windowEnd,
                                        const std::function<bool()>& isCanceled, QSet<QString>& seenPackageNumbers,
                                        SageSalesDayDto& outDay, QString& outError) const
{
    SageSalesDayDto day;
    day.m_date = date;
    day.m_hourBins = QList<SageSalesBinDto>(SAGE_SALES_HOURS_PER_DAY);
    day.m_isVisitorsProvided = false;
    const QDateTime windowStart = date.startOfDay(kstTimeZone());
    bool hasNext = windowEnd >= windowStart;
    for (int page = SAGE_NAVER_ORDERS_FIRST_PAGE; hasNext; ++page) {
        const QString query = ordersQuery(windowStart, windowEnd, page);
        const SageMallHttpReply reply = SageMallHttp::get(
            [this, &query, &accessToken]() {
                QNetworkRequest request(QUrl(m_host + SAGE_NAVER_ORDERS_PATH + SAGE_HTTP_QUERY_MARK + query));
                request.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION, SAGE_MALL_BEARER_FORMAT.arg(accessToken).toUtf8());
                return request;
            },
            SageMall::Naver, m_requestLimiter, isCanceled);
        if (reply.m_isCanceled) {
            outError = SAGE_MALL_ERROR_CANCELED.arg(mallSectionName(SageMall::Naver));
            return false;
        }
        if (reply.m_status != SAGE_HTTP_OK) {
            outError = SageMallHttp::failureMessage(reply);
            return false;
        }
        if (!addProductOrders(reply.m_body, windowStart, windowEnd, seenPackageNumbers, day.m_hourBins, hasNext,
                              outError)) {
            return false;
        }
    }
    outDay = day;
    return true;
}
