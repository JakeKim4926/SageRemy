#include "infra/mall/SageCafe24ApiProbe.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageCafe24MallSalesSource.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallJsonValue.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QByteArray>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QNetworkRequest>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTime>
#include <QTimeZone>
#include <QUrl>
#include <QVariant>

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>

namespace {

SageMallHttpReply sendBearerRequest(const QUrl& url, const QString& accessToken, SageMallRequestLimiter& limiter,
                                    const std::function<bool()>& isCanceled)
{
    QNetworkRequest request(url);
    request.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION, SAGE_MALL_BEARER_FORMAT.arg(accessToken).toUtf8());
    request.setRawHeader(SAGE_HTTP_HEADER_CONTENT_TYPE, SAGE_HTTP_JSON_CONTENT_TYPE);
    return SageMallHttp::get([&request]() { return request; }, SageMall::Cafe24, limiter, isCanceled);
}

SageMallHttpReply sendProbeRequest(
    const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>& buildApiUrl,
    const QString& mallId, const QString& accessToken, const QString& path, const QString& query,
    SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled, QString& outError)
{
    QUrl url;
    if (!buildApiUrl(mallId, path, url, outError)) {
        return {};
    }
    url.setQuery(query);
    return sendBearerRequest(url, accessToken, limiter, isCanceled);
}

std::optional<QString> visitorsArrayKey(const QJsonObject& response)
{
    const QStringList keys = response.keys();
    for (const QString& key : keys) {
        if (response.value(key).isArray()) {
            return key;
        }
    }
    return std::nullopt;
}

QJsonArray visitorsItems(const QJsonObject& response)
{
    const std::optional<QString> arrayKey = visitorsArrayKey(response);
    if (!arrayKey.has_value()) {
        return QJsonArray();
    }
    return response.value(arrayKey.value()).toArray();
}

QString visitorsSummary(const QByteArray& body)
{
    const QJsonObject response = QJsonDocument::fromJson(body).object();
    const QStringList keys = response.keys();
    const QString keysText = keys.isEmpty() ? SAGE_MALL_PROBE_NONE : keys.join(SAGE_MALL_PROBE_LIST_SEPARATOR);
    const std::optional<QString> arrayKey = visitorsArrayKey(response);
    if (!arrayKey.has_value()) {
        return SAGE_CAFE24_PROBE_VISITORS_SUMMARY_FORMAT.arg(keysText, SAGE_CAFE24_PROBE_VISITORS_NO_ARRAY);
    }
    const QString arrayText = SAGE_CAFE24_PROBE_VISITORS_ARRAY_FORMAT.arg(
        arrayKey.value(), QString::number(response.value(arrayKey.value()).toArray().size()));
    return SAGE_CAFE24_PROBE_VISITORS_SUMMARY_FORMAT.arg(keysText, arrayText);
}

QString hourRange(const QJsonArray& items)
{
    std::optional<int> minHour;
    std::optional<int> maxHour;
    for (const QJsonValue& item : items) {
        bool isNumber = false;
        const int hour = item.toObject().value(SAGE_CAFE24_KEY_HOUR).toVariant().toString().toInt(&isNumber);
        if (!isNumber) {
            continue;
        }
        minHour = std::min(minHour.value_or(hour), hour);
        maxHour = std::max(maxHour.value_or(hour), hour);
    }
    if (!minHour.has_value() || !maxHour.has_value()) {
        return SAGE_MALL_PROBE_NONE;
    }
    return SAGE_CAFE24_PROBE_RANGE_FORMAT.arg(QString::number(minHour.value()), QString::number(maxHour.value()));
}

std::optional<double> probeAmount(const QJsonValue& value)
{
    bool isNumber = false;
    const double amount = value.toString().toDouble(&isNumber);
    if (!value.isString() || !isNumber || !std::isfinite(amount)) {
        return std::nullopt;
    }
    return amount;
}

std::optional<double> itemsPaymentSum(const QJsonArray& items)
{
    double sum = SAGE_CAFE24_PROBE_ZERO_AMOUNT;
    for (const QJsonValue& item : items) {
        const std::optional<double> paymentAmount = probeAmount(item.toObject().value(SAGE_CAFE24_KEY_PAYMENT_AMOUNT));
        if (!paymentAmount.has_value()) {
            return std::nullopt;
        }
        sum += paymentAmount.value();
    }
    return sum;
}

std::optional<double> chargedShippingFee(const QJsonObject& initialOrderAmount)
{
    const std::optional<double> shippingFee = probeAmount(initialOrderAmount.value(SAGE_CAFE24_KEY_SHIPPING_FEE));
    const std::optional<double> shippingFeeDiscount =
        probeAmount(initialOrderAmount.value(SAGE_CAFE24_KEY_SHIPPING_FEE_DISCOUNT_AMOUNT));
    const std::optional<double> couponShippingFee =
        probeAmount(initialOrderAmount.value(SAGE_CAFE24_KEY_COUPON_SHIPPING_FEE_AMOUNT));
    if (!shippingFee.has_value() || !shippingFeeDiscount.has_value() || !couponShippingFee.has_value()) {
        return std::nullopt;
    }
    return shippingFee.value() - shippingFeeDiscount.value() - couponShippingFee.value();
}

void addOtherNonZeroAmountFields(const QJsonObject& initialOrderAmount, QStringList& outFields)
{
    const QStringList usedKeys = {SAGE_CAFE24_KEY_SHIPPING_FEE, SAGE_CAFE24_KEY_SHIPPING_FEE_DISCOUNT_AMOUNT,
                                  SAGE_CAFE24_KEY_COUPON_SHIPPING_FEE_AMOUNT, SAGE_CAFE24_KEY_PAYMENT_AMOUNT};
    const QStringList keys = initialOrderAmount.keys();
    for (const QString& key : keys) {
        const std::optional<double> amount = probeAmount(initialOrderAmount.value(key));
        if (usedKeys.contains(key) || outFields.contains(key) || !amount.has_value() ||
            amount.value() == SAGE_CAFE24_PROBE_ZERO_AMOUNT) {
            continue;
        }
        outFields.append(key);
    }
}

bool probeVisitors(const std::function<QUrl(const QString& path)>& buildAnalyticsApiUrl, const QString& mallId,
                   const QString& accessToken, const QDate& today, SageMallRequestLimiter& limiter,
                   const std::function<bool()>& isCanceled, SageMallProbeReport& report)
{
    QUrl url = buildAnalyticsApiUrl(SAGE_CAFE24_VISITORS_VIEW_PATH);
    const QString visitorsLabel = SAGE_CAFE24_PROBE_LABEL_VISITORS.arg(
        SAGE_CAFE24_QUERY_FORMAT_TYPE, SAGE_CAFE24_FORMAT_TYPE_HOUR, SAGE_CAFE24_QUERY_DEVICE_TYPE,
        SAGE_CAFE24_DEVICE_TYPE_TOTAL, SAGE_CAFE24_QUERY_LIMIT, QString::number(SAGE_CAFE24_PROBE_VISITORS_LIMIT));
    for (const int daysAgo : SAGE_MALL_PROBE_DAYS_AGO) {
        const QDate day = today.addDays(-daysAgo);
        url.setQuery(SageCafe24ApiProbe::visitorsQuery(mallId, day));
        const SageMallHttpReply reply = sendBearerRequest(url, accessToken, limiter, isCanceled);
        if (reply.m_isCanceled) {
            return false;
        }
        const QString label =
            SAGE_MALL_PROBE_DAY_LABEL_FORMAT.arg(visitorsLabel, QString::number(daysAgo), day.toString(Qt::ISODate));
        SageCafe24ApiProbe::addVisitorsReply(label, reply, report);
        if (reply.m_status == SAGE_HTTP_FORBIDDEN) {
            return true;
        }
        if (daysAgo == SAGE_SALES_ONE_DAY && SageMallHttp::isSuccessStatus(reply.m_status)) {
            SageCafe24ApiProbe::addVisitorsItems(reply.m_body, report);
        }
    }
    return true;
}

bool probeOrderCount(
    const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>& buildApiUrl,
    const QString& mallId, const QString& accessToken, const QString& query, const QString& label,
    SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled, SageMallProbeReport& report,
    std::optional<int>& outCount)
{
    QString error;
    const SageMallHttpReply reply = sendProbeRequest(buildApiUrl, mallId, accessToken, SAGE_CAFE24_ORDERS_COUNT_PATH,
                                                     query, limiter, isCanceled, error);
    if (reply.m_isCanceled) {
        return false;
    }
    outCount.reset();
    if (!error.isEmpty()) {
        report.addLine(label, error);
        return true;
    }
    const std::optional<int> count = SageCafe24ApiProbe::orderCount(reply.m_body);
    const QString countText = count.has_value() ? QString::number(count.value()) : SAGE_MALL_PROBE_NONE;
    report.addReply(label, reply, SAGE_CAFE24_PROBE_COUNT_FORMAT.arg(SAGE_CAFE24_KEY_COUNT, countText));
    if (SageMallHttp::isSuccessStatus(reply.m_status)) {
        outCount = count;
    }
    return true;
}

bool probeOrderFields(
    const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>& buildApiUrl,
    const QString& mallId, const QString& accessToken, const QDate& today, SageMallRequestLimiter& limiter,
    const std::function<bool()>& isCanceled, SageMallProbeReport& report)
{
    const QDate startDate = today.addDays(-SAGE_CAFE24_PROBE_ORDERS_DAYS_AGO);
    const QDate endDate = today.addDays(-SAGE_SALES_ONE_DAY);
    const QString label = SAGE_CAFE24_PROBE_LABEL_ORDERS.arg(
        QString::number(SAGE_CAFE24_PROBE_ORDERS_DAYS_AGO), SAGE_CAFE24_QUERY_LIMIT,
        QString::number(SAGE_CAFE24_PROBE_ORDERS_LIMIT), SAGE_CAFE24_QUERY_EMBED, SAGE_CAFE24_EMBED_ITEMS);
    QString error;
    const SageMallHttpReply reply =
        sendProbeRequest(buildApiUrl, mallId, accessToken, SAGE_CAFE24_ORDERS_PATH,
                         SageCafe24ApiProbe::ordersQuery(startDate, endDate), limiter, isCanceled, error);
    if (reply.m_isCanceled) {
        return false;
    }
    if (!error.isEmpty()) {
        report.addLine(label, error);
        return true;
    }
    const QJsonArray orders = QJsonDocument::fromJson(reply.m_body).object().value(SAGE_CAFE24_KEY_ORDERS).toArray();
    report.addReply(label, reply, SAGE_MALL_PROBE_COUNT_FORMAT.arg(orders.size()));
    report.addFieldNames(SAGE_CAFE24_PROBE_LABEL_FIELDS.arg(SAGE_CAFE24_QUERY_EMBED, SAGE_CAFE24_EMBED_ITEMS),
                         SageCafe24ApiProbe::firstOrder(reply.m_body));
    return true;
}

bool probeOrderAmounts(
    const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>& buildApiUrl,
    const QString& mallId, const QString& accessToken, const QDate& today, SageMallRequestLimiter& limiter,
    const std::function<bool()>& isCanceled, SageMallProbeReport& report)
{
    const SageCafe24PaymentDateRange paymentDateRange{today.addDays(-SAGE_CAFE24_PROBE_ORDERS_DAYS_AGO),
                                                      today.addDays(-SAGE_SALES_ONE_DAY)};
    const QString firstPage = QString::number(SAGE_CAFE24_PROBE_FIRST_PAGE);
    const QString daysAgo = QString::number(SAGE_CAFE24_PROBE_ORDERS_DAYS_AGO);
    const QString label = SAGE_CAFE24_PROBE_LABEL_ORDER_AMOUNTS.arg(
        firstPage, daysAgo, SAGE_CAFE24_QUERY_DATE_TYPE, SAGE_CAFE24_DATE_TYPE_PAY_DATE, SAGE_CAFE24_QUERY_LIMIT,
        QString::number(SAGE_CAFE24_ORDERS_PAGE_SIZE), SAGE_CAFE24_QUERY_EMBED, SAGE_CAFE24_EMBED_ITEMS);
    QString error;
    const SageMallHttpReply reply =
        sendProbeRequest(buildApiUrl, mallId, accessToken, SAGE_CAFE24_ORDERS_PATH,
                         SageCafe24MallSalesSource::ordersQuery(paymentDateRange, SAGE_CAFE24_ORDERS_FIRST_OFFSET),
                         limiter, isCanceled, error);
    if (reply.m_isCanceled) {
        return false;
    }
    if (!error.isEmpty()) {
        report.addLine(label, error);
        return true;
    }
    report.addReply(label, reply, SageCafe24ApiProbe::orderAmountsSummary(reply.m_body));
    if (!SageMallHttp::isSuccessStatus(reply.m_status)) {
        return true;
    }
    report.addLine(SAGE_CAFE24_PROBE_LABEL_UNKNOWN_ORDER_PLACES.arg(firstPage, SAGE_CAFE24_KEY_ORDER_PLACE_ID),
                   SageCafe24ApiProbe::unknownOrderPlaceIds(reply.m_body));
    report.addLine(
        SAGE_CAFE24_PROBE_LABEL_DISCOUNTED_ITEMS.arg(
            firstPage, QStringList({SAGE_CAFE24_KEY_ADDITIONAL_DISCOUNT_PRICE, SAGE_CAFE24_KEY_COUPON_DISCOUNT_PRICE,
                                    SAGE_CAFE24_KEY_APP_ITEM_DISCOUNT_AMOUNT})
                           .join(SAGE_MALL_PROBE_LIST_SEPARATOR)),
        SageCafe24ApiProbe::discountedItemsSummary(reply.m_body));
    report.addLine(SAGE_CAFE24_PROBE_LABEL_BEFORE_PAYMENT_ITEMS.arg(
                       firstPage, SAGE_CAFE24_BEFORE_PAYMENT_STATUSES.join(SAGE_MALL_PROBE_LIST_SEPARATOR),
                       SAGE_CAFE24_CANCELED_BEFORE_PAYMENT_STATUSES.join(SAGE_MALL_PROBE_LIST_SEPARATOR)),
                   SageCafe24ApiProbe::beforePaymentItemsSummary(reply.m_body));
    std::optional<int> payDateCount;
    if (!probeOrderCount(buildApiUrl, mallId, accessToken,
                         SageCafe24MallSalesSource::ordersCountQuery(paymentDateRange),
                         SAGE_CAFE24_PROBE_LABEL_PAY_DATE_COUNT.arg(daysAgo, SAGE_CAFE24_QUERY_DATE_TYPE,
                                                                    SAGE_CAFE24_DATE_TYPE_PAY_DATE),
                         limiter, isCanceled, report, payDateCount)) {
        return false;
    }
    report.addLine(SAGE_CAFE24_PROBE_LABEL_COUNT_LIST_COMPARE.arg(firstPage, daysAgo, SAGE_CAFE24_QUERY_DATE_TYPE,
                                                                  SAGE_CAFE24_DATE_TYPE_PAY_DATE),
                   SageCafe24ApiProbe::countListComparison(payDateCount, reply.m_body));
    return true;
}

}

bool SageCafe24ApiProbe::run(
    const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>& buildApiUrl,
    const std::function<QUrl(const QString& path)>& buildAnalyticsApiUrl, const QString& mallId,
    const QString& accessToken, const QByteArray& tokenBody, const QDate& today, SageMallRequestLimiter& limiter,
    const std::function<bool()>& isCanceled, SageMallProbeReport& report)
{
    const QJsonObject token = QJsonDocument::fromJson(tokenBody).object();
    for (const QString& key : SAGE_CAFE24_PROBE_TOKEN_KEYS) {
        report.addLine(SAGE_MALL_PROBE_TOKEN_LABEL_FORMAT.arg(key), SageMallProbeReport::valueText(token.value(key)));
    }
    report.addFieldNames(SAGE_CAFE24_PROBE_LABEL_TOKEN_FIELDS, token);

    std::optional<int> yesterdayCount;
    for (const int daysAgo : SAGE_MALL_PROBE_DAYS_AGO) {
        const QString day = today.addDays(-daysAgo).toString(Qt::ISODate);
        const QString label =
            SAGE_MALL_PROBE_DAY_LABEL_FORMAT.arg(SAGE_CAFE24_PROBE_LABEL_COUNT, QString::number(daysAgo), day);
        std::optional<int> count;
        if (!probeOrderCount(buildApiUrl, mallId, accessToken, ordersCountQuery(day, day), label, limiter, isCanceled,
                             report, count)) {
            return false;
        }
        if (daysAgo == SAGE_SALES_ONE_DAY) {
            yesterdayCount = count;
        }
    }

    const QDate yesterday = today.addDays(-SAGE_SALES_ONE_DAY);
    const SageCafe24ProbeTimeRange halfDay = halfDayRange(yesterday);
    const QString halfDayLabel = SAGE_MALL_PROBE_DAY_LABEL_FORMAT.arg(
        SAGE_CAFE24_PROBE_LABEL_HALF_DAY.arg(halfDay.m_start.time().toString(Qt::ISODate),
                                             halfDay.m_end.time().toString(Qt::ISODate)),
        QString::number(SAGE_SALES_ONE_DAY), yesterday.toString(Qt::ISODate));
    std::optional<int> halfDayCount;
    if (!probeOrderCount(buildApiUrl, mallId, accessToken,
                         ordersCountQuery(halfDay.m_start.toString(Qt::ISODate), halfDay.m_end.toString(Qt::ISODate)),
                         halfDayLabel, limiter, isCanceled, report, halfDayCount)) {
        return false;
    }
    report.addLine(SAGE_CAFE24_PROBE_LABEL_HALF_DAY_COMPARE.arg(SAGE_CAFE24_KEY_COUNT),
                   countComparison(yesterdayCount, halfDayCount));

    if (!probeOrderFields(buildApiUrl, mallId, accessToken, today, limiter, isCanceled, report) ||
        !probeOrderAmounts(buildApiUrl, mallId, accessToken, today, limiter, isCanceled, report)) {
        return false;
    }
    return probeVisitors(buildAnalyticsApiUrl, mallId, accessToken, today, limiter, isCanceled, report);
}

SageCafe24ProbeTimeRange SageCafe24ApiProbe::halfDayRange(const QDate& day)
{
    const QTimeZone kstZone = kstTimeZone();
    return {day.startOfDay(kstZone), QDateTime(day, SAGE_CAFE24_PROBE_HALF_DAY_END_TIME, kstZone)};
}

QString SageCafe24ApiProbe::ordersCountQuery(const QString& startDate, const QString& endDate)
{
    return QString::fromLatin1(
        SageMallHttp::formBody({{SAGE_CAFE24_QUERY_START_DATE, startDate}, {SAGE_CAFE24_QUERY_END_DATE, endDate}}));
}

QString SageCafe24ApiProbe::ordersQuery(const QDate& startDate, const QDate& endDate)
{
    return QString::fromLatin1(
        SageMallHttp::formBody({{SAGE_CAFE24_QUERY_START_DATE, startDate.toString(Qt::ISODate)},
                                {SAGE_CAFE24_QUERY_END_DATE, endDate.toString(Qt::ISODate)},
                                {SAGE_CAFE24_QUERY_LIMIT, QString::number(SAGE_CAFE24_PROBE_ORDERS_LIMIT)},
                                {SAGE_CAFE24_QUERY_EMBED, SAGE_CAFE24_EMBED_ITEMS}}));
}

std::optional<int> SageCafe24ApiProbe::orderCount(const QByteArray& body)
{
    const QJsonValue count = QJsonDocument::fromJson(body).object().value(SAGE_CAFE24_KEY_COUNT);
    if (!count.isDouble()) {
        return std::nullopt;
    }
    return count.toInt();
}

QJsonValue SageCafe24ApiProbe::firstOrder(const QByteArray& body)
{
    const QJsonArray orders = QJsonDocument::fromJson(body).object().value(SAGE_CAFE24_KEY_ORDERS).toArray();
    if (orders.isEmpty()) {
        return QJsonValue();
    }
    return orders.first();
}

QString SageCafe24ApiProbe::countComparison(const std::optional<int>& dayCount, const std::optional<int>& halfDayCount)
{
    if (!dayCount.has_value() || !halfDayCount.has_value()) {
        return SAGE_CAFE24_PROBE_NOT_COMPARABLE;
    }
    if (dayCount.value() == SAGE_MALL_PROBE_COUNT_NONE) {
        return SAGE_CAFE24_PROBE_EMPTY_DAY_FORMAT.arg(SAGE_CAFE24_PROBE_NOT_COMPARABLE,
                                                      QString::number(SAGE_MALL_PROBE_COUNT_NONE));
    }
    return dayCount.value() == halfDayCount.value() ? SAGE_CAFE24_PROBE_SAME : SAGE_CAFE24_PROBE_DIFFERENT;
}

QString SageCafe24ApiProbe::countListComparison(const std::optional<int>& count, const QByteArray& listBody)
{
    const QJsonArray orders = QJsonDocument::fromJson(listBody).object().value(SAGE_CAFE24_KEY_ORDERS).toArray();
    QSet<QString> orderIds;
    for (const QJsonValue& order : orders) {
        orderIds.insert(order.toObject().value(SAGE_CAFE24_KEY_ORDER_ID).toVariant().toString());
    }
    const QString countText = count.has_value() ? QString::number(count.value()) : SAGE_MALL_PROBE_NONE;
    const QString limitText = QString::number(SAGE_CAFE24_ORDERS_PAGE_SIZE);
    QString comparison;
    if (orders.size() >= SAGE_CAFE24_ORDERS_PAGE_SIZE) {
        comparison = SAGE_CAFE24_PROBE_LIST_FULL_FORMAT.arg(SAGE_CAFE24_QUERY_LIMIT, limitText,
                                                            SAGE_CAFE24_PROBE_NOT_COMPARABLE);
    } else {
        const QString result = !count.has_value()                 ? SAGE_CAFE24_PROBE_NOT_COMPARABLE
                               : count.value() == orderIds.size() ? SAGE_CAFE24_PROBE_SAME
                                                                  : SAGE_CAFE24_PROBE_DIFFERENT;
        comparison = SAGE_CAFE24_PROBE_LIST_NOT_FULL_FORMAT.arg(SAGE_CAFE24_QUERY_LIMIT, limitText, result);
    }
    return SAGE_CAFE24_PROBE_COUNT_LIST_FORMAT.arg(SAGE_CAFE24_KEY_COUNT, countText, SAGE_CAFE24_KEY_ORDER_ID,
                                                   QString::number(orderIds.size()), comparison);
}

QString SageCafe24ApiProbe::visitorsQuery(const QString& mallId, const QDate& day)
{
    const QString date = day.toString(Qt::ISODate);
    return QString::fromLatin1(
        SageMallHttp::formBody({{SAGE_CAFE24_QUERY_MALL_ID, mallId},
                                {SAGE_CAFE24_QUERY_SHOP_NO, QString::number(SAGE_CAFE24_DEFAULT_SHOP_NO)},
                                {SAGE_CAFE24_QUERY_START_DATE, date},
                                {SAGE_CAFE24_QUERY_END_DATE, date},
                                {SAGE_CAFE24_QUERY_FORMAT_TYPE, SAGE_CAFE24_FORMAT_TYPE_HOUR},
                                {SAGE_CAFE24_QUERY_DEVICE_TYPE, SAGE_CAFE24_DEVICE_TYPE_TOTAL},
                                {SAGE_CAFE24_QUERY_LIMIT, QString::number(SAGE_CAFE24_PROBE_VISITORS_LIMIT)}}));
}

void SageCafe24ApiProbe::addVisitorsReply(const QString& label, const SageMallHttpReply& reply,
                                          SageMallProbeReport& report)
{
    if (reply.m_status == SAGE_HTTP_FORBIDDEN) {
        const QString errorPreview =
            QString::fromUtf8(reply.m_body).left(SAGE_MALL_CONNECTION_BODY_PREVIEW).simplified();
        report.addLine(label,
                       SAGE_CAFE24_PROBE_VISITORS_FORBIDDEN_FORMAT.arg(QString::number(reply.m_status), errorPreview));
        return;
    }
    report.addReply(label, reply, visitorsSummary(reply.m_body));
}

QString SageCafe24ApiProbe::orderAmountsSummary(const QByteArray& body)
{
    const QJsonArray orders = QJsonDocument::fromJson(body).object().value(SAGE_CAFE24_KEY_ORDERS).toArray();
    int differentCount = SAGE_MALL_PROBE_COUNT_NONE;
    int notComparableCount = SAGE_MALL_PROBE_COUNT_NONE;
    QStringList otherFields;
    for (const QJsonValue& order : orders) {
        const QJsonObject orderObject = order.toObject();
        const QJsonObject initialOrderAmount = orderObject.value(SAGE_CAFE24_KEY_INITIAL_ORDER_AMOUNT).toObject();
        const std::optional<double> expected = probeAmount(initialOrderAmount.value(SAGE_CAFE24_KEY_PAYMENT_AMOUNT));
        const std::optional<double> itemsSum = itemsPaymentSum(orderObject.value(SAGE_CAFE24_KEY_ITEMS).toArray());
        const std::optional<double> shippingFee = chargedShippingFee(initialOrderAmount);
        if (!expected.has_value() || !itemsSum.has_value() || !shippingFee.has_value()) {
            ++notComparableCount;
            continue;
        }
        if (std::abs(itemsSum.value() + shippingFee.value() - expected.value()) < SAGE_CAFE24_PROBE_AMOUNT_TOLERANCE) {
            continue;
        }
        ++differentCount;
        addOtherNonZeroAmountFields(initialOrderAmount, otherFields);
    }
    return SAGE_CAFE24_PROBE_ORDER_AMOUNTS_FORMAT.arg(
        QString::number(orders.size()), SAGE_CAFE24_KEY_PAYMENT_AMOUNT,
        SAGE_MALL_FIELD_PATH_FORMAT.arg(SAGE_CAFE24_KEY_INITIAL_ORDER_AMOUNT, SAGE_CAFE24_KEY_PAYMENT_AMOUNT),
        QString::number(differentCount), QString::number(notComparableCount), SAGE_CAFE24_KEY_INITIAL_ORDER_AMOUNT,
        otherFields.isEmpty() ? SAGE_MALL_PROBE_NONE : otherFields.join(SAGE_MALL_PROBE_LIST_SEPARATOR));
}

QString SageCafe24ApiProbe::unknownOrderPlaceIds(const QByteArray& body)
{
    const QJsonArray orders = QJsonDocument::fromJson(body).object().value(SAGE_CAFE24_KEY_ORDERS).toArray();
    const QStringList knownIds = SAGE_CAFE24_SMARTSTORE_ORDER_PLACE_IDS + SAGE_CAFE24_COUPANG_ORDER_PLACE_IDS +
                                 SAGE_CAFE24_OTHER_MARKET_ORDER_PLACE_IDS + SAGE_CAFE24_OWN_ORDER_PLACE_IDS;
    QStringList unknownIds;
    for (const QJsonValue& order : orders) {
        const QString orderPlaceId = order.toObject().value(SAGE_CAFE24_KEY_ORDER_PLACE_ID).toVariant().toString();
        if (orderPlaceId.isEmpty() || knownIds.contains(orderPlaceId) || unknownIds.contains(orderPlaceId)) {
            continue;
        }
        unknownIds.append(orderPlaceId);
    }
    return unknownIds.isEmpty() ? SAGE_MALL_PROBE_NONE : unknownIds.join(SAGE_MALL_PROBE_LIST_SEPARATOR);
}

QString SageCafe24ApiProbe::discountedItemsSummary(const QByteArray& body)
{
    const QJsonArray orders = QJsonDocument::fromJson(body).object().value(SAGE_CAFE24_KEY_ORDERS).toArray();
    const QStringList discountKeys = {SAGE_CAFE24_KEY_ADDITIONAL_DISCOUNT_PRICE, SAGE_CAFE24_KEY_COUPON_DISCOUNT_PRICE,
                                      SAGE_CAFE24_KEY_APP_ITEM_DISCOUNT_AMOUNT};
    int itemCount = SAGE_MALL_PROBE_COUNT_NONE;
    int discountedCount = SAGE_MALL_PROBE_COUNT_NONE;
    for (const QJsonValue& order : orders) {
        const QJsonArray items = order.toObject().value(SAGE_CAFE24_KEY_ITEMS).toArray();
        for (const QJsonValue& item : items) {
            ++itemCount;
            const QJsonObject itemObject = item.toObject();
            const bool isDiscounted =
                std::any_of(discountKeys.cbegin(), discountKeys.cend(), [&itemObject](const QString& key) {
                    const std::optional<double> amount = probeAmount(itemObject.value(key));
                    return amount.has_value() && amount.value() != SAGE_CAFE24_PROBE_ZERO_AMOUNT;
                });
            if (isDiscounted) {
                ++discountedCount;
            }
        }
    }
    return SAGE_CAFE24_PROBE_DISCOUNTED_ITEMS_FORMAT.arg(QString::number(discountedCount), QString::number(itemCount));
}

QString SageCafe24ApiProbe::beforePaymentItemsSummary(const QByteArray& body)
{
    const QJsonArray orders = QJsonDocument::fromJson(body).object().value(SAGE_CAFE24_KEY_ORDERS).toArray();
    int itemCount = SAGE_MALL_PROBE_COUNT_NONE;
    int beforePaymentCount = SAGE_MALL_PROBE_COUNT_NONE;
    int canceledBeforePaymentCount = SAGE_MALL_PROBE_COUNT_NONE;
    for (const QJsonValue& order : orders) {
        const QJsonArray items = order.toObject().value(SAGE_CAFE24_KEY_ITEMS).toArray();
        for (const QJsonValue& item : items) {
            ++itemCount;
            const QString orderStatus = item.toObject().value(SAGE_CAFE24_KEY_ORDER_STATUS).toString();
            if (SAGE_CAFE24_BEFORE_PAYMENT_STATUSES.contains(orderStatus)) {
                ++beforePaymentCount;
            } else if (SAGE_CAFE24_CANCELED_BEFORE_PAYMENT_STATUSES.contains(orderStatus)) {
                ++canceledBeforePaymentCount;
            }
        }
    }
    return SAGE_CAFE24_PROBE_BEFORE_PAYMENT_ITEMS_FORMAT.arg(
        QString::number(beforePaymentCount), QString::number(canceledBeforePaymentCount), QString::number(itemCount));
}

void SageCafe24ApiProbe::addVisitorsItems(const QByteArray& body, SageMallProbeReport& report)
{
    const QJsonArray items = visitorsItems(QJsonDocument::fromJson(body).object());
    report.addFieldNames(SAGE_CAFE24_PROBE_LABEL_VISITORS_FIELDS, items.isEmpty() ? QJsonValue() : items.first());
    const QJsonValue firstHour =
        items.isEmpty() ? QJsonValue(QJsonValue::Undefined) : items.first().toObject().value(SAGE_CAFE24_KEY_HOUR);
    report.addLine(SAGE_CAFE24_PROBE_LABEL_VISITORS_HOUR_RANGE.arg(SAGE_CAFE24_KEY_HOUR),
                   SAGE_CAFE24_PROBE_HOUR_RANGE_TYPE_FORMAT.arg(hourRange(items), mallJsonTypeName(firstHour)));
}
