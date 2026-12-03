#include "infra/mall/SageCafe24MallSalesSource.h"

#include "SageDefine.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/SageInfraLog.h"
#include "infra/mall/SageCafe24AccessTokenSource.h"
#include "infra/mall/SageMallDataCheckLog.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallErrorDetail.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallJsonValue.h"
#include "infra/mall/SageMallRequestLimiter.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QNetworkRequest>
#include <QStringList>
#include <QTime>
#include <QTimeZone>
#include <QVariant>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

bool isOrderPlaceIncluded(const QString& orderPlaceId, const SageCafe24OrderPlaces& orderPlaces)
{
    if (SAGE_CAFE24_SMARTSTORE_ORDER_PLACE_IDS.contains(orderPlaceId)) {
        return orderPlaces.m_isSmartstoreIncluded;
    }
    if (SAGE_CAFE24_COUPANG_ORDER_PLACE_IDS.contains(orderPlaceId)) {
        return orderPlaces.m_isCoupangIncluded;
    }
    if (SAGE_CAFE24_OTHER_MARKET_ORDER_PLACE_IDS.contains(orderPlaceId)) {
        return orderPlaces.m_isOtherMarketIncluded;
    }
    return true;
}

QString shownValue(const QJsonValue& value)
{
    return value.toVariant().toString();
}

bool readText(const QJsonObject& object, const QString& key, QString& outText, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = object.value(key);
    if (!value.isString() || value.toString().isEmpty()) {
        outError = mallResponseValueError(SAGE_CAFE24_ERROR_ORDER_VALUE,
                                          SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(key, mallJsonValueText(value)));
        return false;
    }
    outText = value.toString();
    return true;
}

bool readAmount(const QJsonObject& object, const QString& key, const QString& shownKey, double& outAmount,
                SageMallFetchErrorDto& outError)
{
    const QJsonValue value = object.value(key);
    bool isNumber = false;
    const double amount = value.toString().toDouble(&isNumber);
    if (!value.isString() || !isNumber || !std::isfinite(amount)) {
        outError = mallResponseValueError(
            SAGE_CAFE24_ERROR_AMOUNT, SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(shownKey, mallJsonValueText(value)));
        return false;
    }
    outAmount = amount;
    return true;
}

bool readAmountNotingNegative(const QJsonObject& object, const QString& key, const QString& shownKey, double& outAmount,
                              QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError)
{
    if (!readAmount(object, key, shownKey, outAmount, outError)) {
        return false;
    }
    if (outAmount < SAGE_CAFE24_MIN_AMOUNT) {
        dataCheckNotes.append(mallDataCheckNote(SAGE_MALL_CHECK_NEGATIVE_AMOUNT,
                                                mallDataCheckValues({{shownKey, shownValue(object.value(key))}})));
    }
    return true;
}

bool readQuantity(const QJsonObject& item, const QString& key, double minimumQuantity, double& outQuantity,
                  QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = item.value(key);
    if (!value.isDouble()) {
        outError = mallResponseValueError(SAGE_CAFE24_ERROR_QUANTITY,
                                          SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(key, mallJsonValueText(value)));
        return false;
    }
    if (!isMallJsonWholeNumber(value) || value.toDouble() < minimumQuantity) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_MALL_CHECK_QUANTITY, mallDataCheckValues({{key, shownValue(value)}})));
    }
    outQuantity = value.toDouble();
    return true;
}

bool readShippingFee(const QJsonObject& order, double& outShippingFee, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                     SageMallFetchErrorDto& outError)
{
    const QJsonValue amountValue = order.value(SAGE_CAFE24_KEY_INITIAL_ORDER_AMOUNT);
    if (!amountValue.isObject()) {
        outError = mallResponseValueError(
            SAGE_CAFE24_ERROR_AMOUNT, SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_CAFE24_KEY_INITIAL_ORDER_AMOUNT,
                                                                                  mallJsonValueText(amountValue)));
        return false;
    }
    const QJsonObject initialOrderAmount = amountValue.toObject();
    double shippingFee = SAGE_SALES_EMPTY_VALUE;
    double shippingFeeDiscount = SAGE_SALES_EMPTY_VALUE;
    double couponShippingFee = SAGE_SALES_EMPTY_VALUE;
    if (!readAmount(initialOrderAmount, SAGE_CAFE24_KEY_SHIPPING_FEE,
                    SAGE_MALL_FIELD_PATH_FORMAT.arg(SAGE_CAFE24_KEY_INITIAL_ORDER_AMOUNT, SAGE_CAFE24_KEY_SHIPPING_FEE),
                    shippingFee, outError) ||
        !readAmountNotingNegative(initialOrderAmount, SAGE_CAFE24_KEY_SHIPPING_FEE_DISCOUNT_AMOUNT,
                                  SAGE_MALL_FIELD_PATH_FORMAT.arg(SAGE_CAFE24_KEY_INITIAL_ORDER_AMOUNT,
                                                                  SAGE_CAFE24_KEY_SHIPPING_FEE_DISCOUNT_AMOUNT),
                                  shippingFeeDiscount, dataCheckNotes, outError) ||
        !readAmountNotingNegative(initialOrderAmount, SAGE_CAFE24_KEY_COUPON_SHIPPING_FEE_AMOUNT,
                                  SAGE_MALL_FIELD_PATH_FORMAT.arg(SAGE_CAFE24_KEY_INITIAL_ORDER_AMOUNT,
                                                                  SAGE_CAFE24_KEY_COUPON_SHIPPING_FEE_AMOUNT),
                                  couponShippingFee, dataCheckNotes, outError)) {
        return false;
    }
    const double chargedShippingFee = shippingFee - shippingFeeDiscount - couponShippingFee;
    if (chargedShippingFee < SAGE_CAFE24_MIN_SHIPPING_FEE) {
        dataCheckNotes.append(mallDataCheckNote(
            SAGE_CAFE24_CHECK_SHIPPING_FEE,
            mallDataCheckValues({{SAGE_CAFE24_KEY_INITIAL_ORDER_AMOUNT, QString::number(chargedShippingFee)}})));
    }
    outShippingFee = chargedShippingFee;
    return true;
}

bool isEmptyValue(const QJsonValue& value)
{
    return value.isNull() || value.isUndefined() || value == QJsonValue(QString());
}

bool readItemAmountOrZero(const QJsonObject& item, const QString& key, double& outAmount,
                          SageMallFetchErrorDto& outError)
{
    if (isEmptyValue(item.value(key))) {
        outAmount = SAGE_SALES_EMPTY_VALUE;
        return true;
    }
    return readAmount(item, key, key, outAmount, outError);
}

bool readItemDiscountOrZero(const QJsonObject& item, const QString& key, double& outAmount,
                            QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError)
{
    if (isEmptyValue(item.value(key))) {
        outAmount = SAGE_SALES_EMPTY_VALUE;
        return true;
    }
    return readAmountNotingNegative(item, key, key, outAmount, dataCheckNotes, outError);
}

bool readItemPaymentAmount(const QJsonObject& item, double quantity, double& outPaymentAmount,
                           QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError)
{
    if (!isEmptyValue(item.value(SAGE_CAFE24_KEY_PAYMENT_AMOUNT))) {
        return readAmountNotingNegative(item, SAGE_CAFE24_KEY_PAYMENT_AMOUNT, SAGE_CAFE24_KEY_PAYMENT_AMOUNT,
                                        outPaymentAmount, dataCheckNotes, outError);
    }
    double productPrice = SAGE_SALES_EMPTY_VALUE;
    double optionPrice = SAGE_SALES_EMPTY_VALUE;
    double additionalDiscount = SAGE_SALES_EMPTY_VALUE;
    double couponDiscount = SAGE_SALES_EMPTY_VALUE;
    double appItemDiscount = SAGE_SALES_EMPTY_VALUE;
    if (!readAmount(item, SAGE_CAFE24_KEY_PRODUCT_PRICE, SAGE_CAFE24_KEY_PRODUCT_PRICE, productPrice, outError) ||
        !readItemAmountOrZero(item, SAGE_CAFE24_KEY_OPTION_PRICE, optionPrice, outError) ||
        !readItemDiscountOrZero(item, SAGE_CAFE24_KEY_ADDITIONAL_DISCOUNT_PRICE, additionalDiscount, dataCheckNotes,
                                outError) ||
        !readItemDiscountOrZero(item, SAGE_CAFE24_KEY_COUPON_DISCOUNT_PRICE, couponDiscount, dataCheckNotes,
                                outError) ||
        !readItemDiscountOrZero(item, SAGE_CAFE24_KEY_APP_ITEM_DISCOUNT_AMOUNT, appItemDiscount, dataCheckNotes,
                                outError)) {
        return false;
    }
    const double paymentAmount =
        (productPrice + optionPrice) * quantity - additionalDiscount - couponDiscount - appItemDiscount;
    if (paymentAmount < SAGE_CAFE24_MIN_ITEM_PAYMENT_AMOUNT) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_CAFE24_CHECK_ITEM_PAYMENT_AMOUNT,
                              mallDataCheckValues({{SAGE_CAFE24_KEY_PAYMENT_AMOUNT, QString::number(paymentAmount)}})));
    }
    outPaymentAmount = paymentAmount;
    return true;
}

bool readClaimQuantity(const QJsonObject& item, double quantity, const QString& orderStatus, double& outClaimQuantity,
                       QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError)
{
    const bool isRefundCompleted = SAGE_CAFE24_REFUND_COMPLETED_STATUSES.contains(orderStatus);
    if (isEmptyValue(item.value(SAGE_CAFE24_KEY_CLAIM_QUANTITY))) {
        outClaimQuantity = isRefundCompleted ? quantity : SAGE_CAFE24_NO_CLAIM_QUANTITY;
        return true;
    }
    if (!readQuantity(item, SAGE_CAFE24_KEY_CLAIM_QUANTITY, SAGE_CAFE24_MIN_CLAIM_QUANTITY, outClaimQuantity,
                      dataCheckNotes, outError)) {
        return false;
    }
    if (isRefundCompleted && outClaimQuantity == SAGE_CAFE24_NO_CLAIM_QUANTITY) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_CAFE24_CHECK_COMPLETED_WITHOUT_CLAIM,
                              mallDataCheckValues({{SAGE_CAFE24_KEY_CLAIM_QUANTITY, QString::number(outClaimQuantity)},
                                                   {SAGE_CAFE24_KEY_ORDER_STATUS, orderStatus}})));
    }
    return true;
}

bool readOrderStatus(const QJsonObject& item, QString& outOrderStatus, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                     SageMallFetchErrorDto& outError)
{
    if (!readText(item, SAGE_CAFE24_KEY_ORDER_STATUS, outOrderStatus, outError)) {
        return false;
    }
    if (!SAGE_CAFE24_ORDER_STATUSES.contains(outOrderStatus)) {
        dataCheckNotes.append(mallDataCheckNote(SAGE_CAFE24_CHECK_UNKNOWN_ORDER_STATUS,
                                                mallDataCheckValues({{SAGE_CAFE24_KEY_ORDER_STATUS, outOrderStatus}})));
    }
    if (SAGE_CAFE24_BEFORE_PAYMENT_STATUSES.contains(outOrderStatus)) {
        dataCheckNotes.append(mallDataCheckNote(SAGE_CAFE24_CHECK_BEFORE_PAYMENT_STATUS,
                                                mallDataCheckValues({{SAGE_CAFE24_KEY_ORDER_STATUS, outOrderStatus}})));
    }
    return true;
}

bool addItem(const QJsonObject& item, SageSalesBinDto& bin, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
             SageMallFetchErrorDto& outError)
{
    double quantity = SAGE_SALES_EMPTY_VALUE;
    QString orderStatus;
    if (!readQuantity(item, SAGE_CAFE24_KEY_QUANTITY, SAGE_CAFE24_MIN_QUANTITY, quantity, dataCheckNotes, outError) ||
        !readOrderStatus(item, orderStatus, dataCheckNotes, outError)) {
        return false;
    }
    if (orderStatus.startsWith(SAGE_CAFE24_EXCHANGE_STATUS_PREFIX) ||
        SAGE_CAFE24_CANCELED_BEFORE_PAYMENT_STATUSES.contains(orderStatus)) {
        return true;
    }
    double paymentAmount = SAGE_SALES_EMPTY_VALUE;
    double claimQuantity = SAGE_SALES_EMPTY_VALUE;
    if (!readItemPaymentAmount(item, quantity, paymentAmount, dataCheckNotes, outError) ||
        !readClaimQuantity(item, quantity, orderStatus, claimQuantity, dataCheckNotes, outError)) {
        return false;
    }
    if (claimQuantity > quantity) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_CAFE24_CHECK_CLAIM_OVER_QUANTITY,
                              mallDataCheckValues({{SAGE_CAFE24_KEY_CLAIM_QUANTITY, QString::number(claimQuantity)},
                                                   {SAGE_CAFE24_KEY_QUANTITY, QString::number(quantity)}})));
    }
    bin.m_productOrders += SAGE_MALL_ONE_PRODUCT_ORDER;
    bin.m_paidProductAmount += paymentAmount;
    if (!SAGE_CAFE24_REFUND_COMPLETED_STATUSES.contains(orderStatus)) {
        return true;
    }
    bin.m_refundedProductAmount += paymentAmount * refundedQuantityRatio(claimQuantity, quantity);
    if (claimQuantity >= quantity) {
        bin.m_refundedProductOrders += SAGE_MALL_ONE_PRODUCT_ORDER;
    }
    return true;
}

bool addOrder(const QJsonObject& order, const QString& orderId, SageSalesBinDto& bin,
              QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError)
{
    const qsizetype firstOrderNoteIndex = dataCheckNotes.size();
    const QString orderDetail = SAGE_MALL_ERROR_ORDER_ID_DETAIL_FORMAT.arg(orderId);
    const QJsonValue itemsValue = order.value(SAGE_CAFE24_KEY_ITEMS);
    if (!itemsValue.isArray()) {
        outError = mallResponseValueError(
            SAGE_CAFE24_ERROR_ITEMS,
            SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_CAFE24_KEY_ITEMS, mallJsonValueText(itemsValue)));
        appendMallErrorDetail(outError, orderDetail);
        return false;
    }
    const QJsonArray items = itemsValue.toArray();
    if (items.isEmpty()) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_CAFE24_CHECK_ITEMS_EMPTY,
                              mallDataCheckValues({{SAGE_CAFE24_KEY_ITEMS, QString::number(items.size())}})));
        setMallDataCheckSubject(dataCheckNotes, firstOrderNoteIndex, orderDetail);
        return true;
    }
    double shippingFee = SAGE_SALES_EMPTY_VALUE;
    const bool isShippingFeeRead = readShippingFee(order, shippingFee, dataCheckNotes, outError);
    setMallDataCheckSubject(dataCheckNotes, firstOrderNoteIndex, orderDetail);
    if (!isShippingFeeRead) {
        appendMallErrorDetail(outError, orderDetail);
        return false;
    }
    bool hasPaidItem = false;
    for (qsizetype index = SAGE_FIRST_INDEX; index < items.size(); ++index) {
        const QJsonValue itemValue = items.at(index);
        if (!itemValue.isObject()) {
            outError = mallResponseValueError(
                SAGE_CAFE24_ERROR_NOT_OBJECT,
                SAGE_MALL_ERROR_KEY_INDEX_VALUE_DETAIL_FORMAT.arg(SAGE_CAFE24_KEY_ITEMS, QString::number(index),
                                                                  mallJsonValueText(itemValue)));
            appendMallErrorDetail(outError, orderDetail);
            return false;
        }
        const QJsonObject item = itemValue.toObject();
        const QString itemDetail =
            SAGE_CAFE24_ERROR_ITEM_DETAIL_FORMAT.arg(orderId, shownValue(item.value(SAGE_CAFE24_KEY_ORDER_ITEM_CODE)));
        const qsizetype firstItemNoteIndex = dataCheckNotes.size();
        const bool isItemAdded = addItem(item, bin, dataCheckNotes, outError);
        setMallDataCheckSubject(dataCheckNotes, firstItemNoteIndex, itemDetail);
        if (!isItemAdded) {
            appendMallErrorDetail(outError, itemDetail);
            return false;
        }
        hasPaidItem = hasPaidItem || !SAGE_CAFE24_CANCELED_BEFORE_PAYMENT_STATUSES.contains(
                                         item.value(SAGE_CAFE24_KEY_ORDER_STATUS).toString());
    }
    if (hasPaidItem) {
        bin.m_shippingFee += shippingFee;
    }
    return true;
}

bool readPaymentDate(const QJsonObject& order, QDateTime& outPaymentDate, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = order.value(SAGE_CAFE24_KEY_PAYMENT_DATE);
    const QDateTime paymentDate = QDateTime::fromString(value.toString(), Qt::ISODateWithMs);
    if (!value.isString() || !paymentDate.isValid() || paymentDate.timeSpec() == Qt::LocalTime) {
        outError = mallResponseValueError(
            SAGE_CAFE24_ERROR_PAYMENT_DATE,
            SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_CAFE24_KEY_PAYMENT_DATE, mallJsonValueText(value)));
        return false;
    }
    outPaymentDate = paymentDate;
    return true;
}

bool readVisitorsItems(const QByteArray& body, QJsonArray& outItems, SageMallFetchErrorDto& outError)
{
    const QJsonDocument document = QJsonDocument::fromJson(body);
    const QJsonObject response = document.object();
    const QStringList keys = response.keys();
    QStringList arrayKeys;
    for (const QString& key : keys) {
        if (response.value(key).isArray()) {
            arrayKeys.append(key);
        }
    }
    if (!document.isObject() || arrayKeys.size() != SAGE_CAFE24_VISITORS_ARRAY_KEY_COUNT) {
        outError = SageMallHttp::responseError(SAGE_CAFE24_ERROR_VISITORS_RESPONSE, QString(), body);
        return false;
    }
    outItems = response.value(arrayKeys.constFirst()).toArray();
    return true;
}

bool readVisitorsHour(const QJsonObject& item, int& outHour, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = item.value(SAGE_CAFE24_KEY_HOUR);
    bool isNumber = false;
    const int hour = shownValue(value).toInt(&isNumber);
    if (!isNumber) {
        outError = mallResponseValueError(
            SAGE_CAFE24_ERROR_VISITORS_VALUE,
            SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_CAFE24_KEY_HOUR, shownValue(value)));
        return false;
    }
    outHour = hour;
    return true;
}

bool endsMallFetch(SageCafe24TokenFailure tokenFailure)
{
    return tokenFailure == SageCafe24TokenFailure::AuthExpired ||
           tokenFailure == SageCafe24TokenFailure::CredentialsSaveFailed;
}

bool readVisitCount(const QJsonObject& item, double& outVisitCount, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = item.value(SAGE_CAFE24_KEY_VISIT_COUNT);
    bool isNumber = value.isDouble();
    const double visitCount = isNumber ? value.toDouble() : value.toString().toDouble(&isNumber);
    if (!isNumber || !std::isfinite(visitCount)) {
        outError = mallResponseValueError(
            SAGE_CAFE24_ERROR_VISITORS_VALUE,
            SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_CAFE24_KEY_VISIT_COUNT, shownValue(value)));
        return false;
    }
    outVisitCount = visitCount;
    return true;
}

}

SageCafe24MallSalesSource::SageCafe24MallSalesSource(
    const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>& buildApiUrl,
    const std::function<QUrl(const QString& path)>& buildAnalyticsApiUrl, SageMallRequestLimiter& requestLimiter,
    const SageCafe24AccessTokenSource& accessTokenSource, const SageMallSettingsRepository& settingsRepository,
    const SageMallDataCheckLog& dataCheckLog)
    : m_buildApiUrl(buildApiUrl)
    , m_buildAnalyticsApiUrl(buildAnalyticsApiUrl)
    , m_requestLimiter(requestLimiter)
    , m_accessTokenSource(accessTokenSource)
    , m_settingsRepository(settingsRepository)
    , m_dataCheckLog(dataCheckLog)
{
}

bool SageCafe24MallSalesSource::canProvideVisitors() const
{
    return true;
}

bool SageCafe24MallSalesSource::canDeductAllRefunds() const
{
    return true;
}

bool SageCafe24MallSalesSource::fetchHourlySales(const SageHourlySalesRequest& request,
                                                 const std::function<bool()>& isCanceled,
                                                 QList<SageSalesDayDto>& outDays, SageMallFetchErrorDto& outError) const
{
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    const bool isFetched = fetchDays(request, isCanceled, outDays, dataCheckNotes, outError);
    m_dataCheckLog.append(SageMall::Cafe24, dataCheckNotes);
    return isFetched;
}

bool SageCafe24MallSalesSource::fetchDays(const SageHourlySalesRequest& request,
                                          const std::function<bool()>& isCanceled, QList<SageSalesDayDto>& outDays,
                                          QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                          SageMallFetchErrorDto& outError) const
{
    outError = SageMallFetchErrorDto{};
    if (!request.m_until.isValid()) {
        outError = mallAppError(SAGE_MALL_ERROR_UNTIL_INVALID, SageMall::Cafe24);
        return false;
    }
    SageCafe24OrderPlaces orderPlaces;
    if (!m_settingsRepository.readCafe24OrderPlaces(orderPlaces, outError)) {
        return false;
    }
    QList<SageSalesDayDto> days = emptySalesDays(request.m_firstDate, request.m_lastDate);
    const QDate lastPaymentDate = std::min(request.m_lastDate, request.m_until.toTimeZone(kstTimeZone()).date());
    const QList<SageCafe24PaymentDateRange> ranges = paymentDateRanges(request.m_firstDate, lastPaymentDate);
    if (ranges.isEmpty()) {
        outDays = days;
        return true;
    }
    SageCafe24AccessToken accessToken;
    if (!m_accessTokenSource.accessToken(isCanceled, accessToken, outError)) {
        return false;
    }
    QSet<QString> seenOrderIds;
    for (const SageCafe24PaymentDateRange& paymentDateRange : ranges) {
        if (!fetchRangePages(paymentDateRange, request.m_until, orderPlaces, isCanceled, accessToken, seenOrderIds,
                             days, dataCheckNotes, outError)) {
            return false;
        }
    }
    if (!fetchVisitors(ranges, isCanceled, accessToken, days, dataCheckNotes, outError)) {
        return false;
    }
    outDays = days;
    return true;
}

QUrl SageCafe24MallSalesSource::analyticsApiUrl(const QString& path)
{
    QUrl url;
    url.setScheme(SAGE_HTTPS_SCHEME);
    url.setHost(SAGE_CAFE24_ANALYTICS_API_HOST);
    url.setPath(path);
    return url;
}

QString SageCafe24MallSalesSource::ordersQuery(const SageCafe24PaymentDateRange& paymentDateRange, int offset)
{
    return QString::fromLatin1(
        SageMallHttp::formBody({{SAGE_CAFE24_QUERY_DATE_TYPE, SAGE_CAFE24_DATE_TYPE_PAY_DATE},
                                {SAGE_CAFE24_QUERY_START_DATE, paymentDateRange.m_from.toString(Qt::ISODate)},
                                {SAGE_CAFE24_QUERY_END_DATE, paymentDateRange.m_to.toString(Qt::ISODate)},
                                {SAGE_CAFE24_QUERY_EMBED, SAGE_CAFE24_EMBED_ITEMS},
                                {SAGE_CAFE24_QUERY_LIMIT, QString::number(SAGE_CAFE24_ORDERS_PAGE_SIZE)},
                                {SAGE_CAFE24_QUERY_OFFSET, QString::number(offset)}}));
}

QString SageCafe24MallSalesSource::ordersCountQuery(const SageCafe24PaymentDateRange& paymentDateRange)
{
    return QString::fromLatin1(
        SageMallHttp::formBody({{SAGE_CAFE24_QUERY_DATE_TYPE, SAGE_CAFE24_DATE_TYPE_PAY_DATE},
                                {SAGE_CAFE24_QUERY_START_DATE, paymentDateRange.m_from.toString(Qt::ISODate)},
                                {SAGE_CAFE24_QUERY_END_DATE, paymentDateRange.m_to.toString(Qt::ISODate)}}));
}

QString SageCafe24MallSalesSource::visitorsQuery(const QString& mallId, const QDate& date)
{
    const QString day = date.toString(Qt::ISODate);
    return QString::fromLatin1(
        SageMallHttp::formBody({{SAGE_CAFE24_QUERY_MALL_ID, mallId},
                                {SAGE_CAFE24_QUERY_SHOP_NO, QString::number(SAGE_CAFE24_DEFAULT_SHOP_NO)},
                                {SAGE_CAFE24_QUERY_START_DATE, day},
                                {SAGE_CAFE24_QUERY_END_DATE, day},
                                {SAGE_CAFE24_QUERY_FORMAT_TYPE, SAGE_CAFE24_FORMAT_TYPE_HOUR},
                                {SAGE_CAFE24_QUERY_DEVICE_TYPE, SAGE_CAFE24_DEVICE_TYPE_TOTAL},
                                {SAGE_CAFE24_QUERY_LIMIT, QString::number(SAGE_CAFE24_VISITORS_LIMIT)}}));
}

QList<SageCafe24PaymentDateRange> SageCafe24MallSalesSource::paymentDateRanges(const QDate& firstDate,
                                                                               const QDate& lastDate)
{
    QList<SageCafe24PaymentDateRange> ranges;
    QDate from = firstDate;
    while (from <= lastDate) {
        const QDate to = std::min(from.addDays(SAGE_CAFE24_PAYMENT_DATE_MAX_SPAN_DAYS), lastDate);
        ranges.append(SageCafe24PaymentDateRange{from, to});
        from = to.addDays(SAGE_SALES_ONE_DAY);
    }
    return ranges;
}

bool SageCafe24MallSalesSource::addOrders(const QByteArray& body, const QDateTime& until,
                                          const SageCafe24OrderPlaces& orderPlaces, QSet<QString>& seenOrderIds,
                                          QSet<QString>& receivedOrderIds, QList<SageSalesDayDto>& days,
                                          qsizetype& outOrderCount, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                          SageMallFetchErrorDto& outError)
{
    const QJsonDocument document = QJsonDocument::fromJson(body);
    const QJsonValue ordersValue = document.object().value(SAGE_CAFE24_KEY_ORDERS);
    if (!document.isObject() || !ordersValue.isArray()) {
        outError = SageMallHttp::responseError(SAGE_CAFE24_ERROR_ORDERS_RESPONSE, QString(), body);
        return false;
    }
    const QTimeZone kstZone = kstTimeZone();
    const QJsonArray orders = ordersValue.toArray();
    for (qsizetype index = SAGE_FIRST_INDEX; index < orders.size(); ++index) {
        const QJsonValue orderValue = orders.at(index);
        if (!orderValue.isObject()) {
            outError = mallResponseValueError(
                SAGE_CAFE24_ERROR_NOT_OBJECT,
                SAGE_MALL_ERROR_KEY_INDEX_VALUE_DETAIL_FORMAT.arg(SAGE_CAFE24_KEY_ORDERS, QString::number(index),
                                                                  mallJsonValueText(orderValue)));
            return false;
        }
        const QJsonObject order = orderValue.toObject();
        QString orderId;
        if (!readText(order, SAGE_CAFE24_KEY_ORDER_ID, orderId, outError)) {
            return false;
        }
        receivedOrderIds.insert(orderId);
        QDateTime paymentDate;
        if (!readPaymentDate(order, paymentDate, outError)) {
            appendMallErrorDetail(outError, SAGE_MALL_ERROR_ORDER_ID_DETAIL_FORMAT.arg(orderId));
            return false;
        }
        const QDateTime kstPaymentDate = paymentDate.toTimeZone(kstZone);
        const qsizetype dayIndex = salesDayIndex(days, kstPaymentDate.date());
        if (dayIndex == SAGE_INDEX_NONE || paymentDate > dayWindowEnd(kstPaymentDate.date(), until)) {
            continue;
        }
        if (!isOrderPlaceIncluded(order.value(SAGE_CAFE24_KEY_ORDER_PLACE_ID).toString(), orderPlaces) ||
            seenOrderIds.contains(orderId)) {
            continue;
        }
        if (!addOrder(order, orderId, days[dayIndex].m_hourBins[kstPaymentDate.time().hour()], dataCheckNotes,
                      outError)) {
            return false;
        }
        seenOrderIds.insert(orderId);
    }
    outOrderCount = orders.size();
    return true;
}

bool SageCafe24MallSalesSource::readOrdersCount(const QByteArray& body, qint64& outCount,
                                                QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                                SageMallFetchErrorDto& outError)
{
    const QJsonDocument document = QJsonDocument::fromJson(body);
    const QJsonValue value = document.object().value(SAGE_CAFE24_KEY_COUNT);
    if (!document.isObject() || !isMallJsonWholeNumber(value)) {
        outError = SageMallHttp::responseError(
            SAGE_CAFE24_ERROR_ORDERS_COUNT_VALUE,
            SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_CAFE24_KEY_COUNT, mallJsonValueText(value)), body);
        return false;
    }
    const qint64 count = value.toInteger();
    if (count < SAGE_CAFE24_MIN_ORDERS_COUNT) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_CAFE24_CHECK_NEGATIVE_ORDERS_COUNT,
                              mallDataCheckValues({{SAGE_CAFE24_KEY_COUNT, QString::number(count)}})));
    }
    outCount = count;
    return true;
}

bool SageCafe24MallSalesSource::addVisitors(const QByteArray& body, const QDate& date, QList<SageSalesDayDto>& days,
                                            QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                            SageMallFetchErrorDto& outError)
{
    QJsonArray items;
    if (!readVisitorsItems(body, items, outError)) {
        return false;
    }
    const qsizetype dayIndex = salesDayIndex(days, date);
    const QString dateDetail = SAGE_MALL_ERROR_DATE_DETAIL_FORMAT.arg(date.toString(Qt::ISODate));
    const qsizetype firstNoteIndex = dataCheckNotes.size();
    QSet<int> seenHours;
    for (const QJsonValue& itemValue : std::as_const(items)) {
        const QJsonObject item = itemValue.toObject();
        int hour = SAGE_SALES_FIRST_HOUR;
        double visitCount = SAGE_SALES_EMPTY_VALUE;
        if (!readVisitorsHour(item, hour, outError) || !readVisitCount(item, visitCount, outError)) {
            return false;
        }
        const QString hourValue = QString::number(hour);
        const QString visitCountValue = QString::number(visitCount);
        if (hour < SAGE_SALES_FIRST_HOUR || hour > SAGE_SALES_LAST_HOUR) {
            dataCheckNotes.append(
                mallDataCheckNote(SAGE_CAFE24_CHECK_VISITORS_HOUR,
                                  mallDataCheckValues({{SAGE_CAFE24_KEY_HOUR, hourValue},
                                                       {SAGE_CAFE24_KEY_VISIT_COUNT, visitCountValue}})));
            continue;
        }
        if (visitCount < SAGE_CAFE24_MIN_VISIT_COUNT) {
            dataCheckNotes.append(
                mallDataCheckNote(SAGE_CAFE24_CHECK_NEGATIVE_VISIT_COUNT,
                                  mallDataCheckValues({{SAGE_CAFE24_KEY_HOUR, hourValue},
                                                       {SAGE_CAFE24_KEY_VISIT_COUNT, visitCountValue}})));
        }
        if (seenHours.contains(hour)) {
            dataCheckNotes.append(
                mallDataCheckNote(SAGE_CAFE24_CHECK_VISITORS_DUPLICATE_HOUR,
                                  mallDataCheckValues({{SAGE_CAFE24_KEY_HOUR, hourValue},
                                                       {SAGE_CAFE24_KEY_VISIT_COUNT, visitCountValue}})));
        }
        seenHours.insert(hour);
        if (dayIndex != SAGE_INDEX_NONE) {
            days[dayIndex].m_hourBins[hour].m_visitors += visitCount;
        }
    }
    setMallDataCheckSubject(dataCheckNotes, firstNoteIndex, dateDetail);
    if (dayIndex != SAGE_INDEX_NONE) {
        days[dayIndex].m_isVisitorsProvided = true;
    }
    return true;
}

bool SageCafe24MallSalesSource::sendRequest(
    const std::function<bool(const QString& mallId, QUrl& outUrl, QString& outError)>& buildUrl,
    const SageCafe24AccessToken& accessToken, const std::function<bool()>& isCanceled, SageMallHttpReply& outReply,
    QString& outError) const
{
    QUrl url;
    if (!buildUrl(accessToken.m_mallId, url, outError)) {
        return false;
    }
    const QByteArray authorization = SAGE_MALL_BEARER_FORMAT.arg(accessToken.m_value).toUtf8();
    outReply = SageMallHttp::get(
        [&url, &authorization]() {
            QNetworkRequest request(url);
            request.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION, authorization);
            request.setRawHeader(SAGE_HTTP_HEADER_CONTENT_TYPE, SAGE_HTTP_JSON_CONTENT_TYPE);
            return request;
        },
        SageMall::Cafe24, m_requestLimiter, isCanceled);
    return true;
}

bool SageCafe24MallSalesSource::requestPage(
    const std::function<bool(const QString& mallId, QUrl& outUrl, QString& outError)>& buildUrl,
    const std::function<bool()>& isCanceled, SageCafe24AccessToken& accessToken, SageMallHttpReply& outReply,
    SageCafe24TokenFailure& outTokenFailure, SageMallFetchErrorDto& outError) const
{
    if (!sendRequest(buildUrl, accessToken, isCanceled, outReply, outError.m_cause)) {
        outError.m_serverResponseState = SageMallServerResponseState::NotApplicable;
        return false;
    }
    if (outReply.m_status != SAGE_HTTP_UNAUTHORIZED || !accessToken.m_isReused) {
        return true;
    }
    const QString rejectedAccessToken = accessToken.m_value;
    if (!m_accessTokenSource.renewAccessToken(rejectedAccessToken, isCanceled, accessToken, outTokenFailure,
                                              outError)) {
        return false;
    }
    if (!sendRequest(buildUrl, accessToken, isCanceled, outReply, outError.m_cause)) {
        outError.m_serverResponseState = SageMallServerResponseState::NotApplicable;
        return false;
    }
    return true;
}

bool SageCafe24MallSalesSource::requestOkPage(
    const std::function<bool(const QString& mallId, QUrl& outUrl, QString& outError)>& buildUrl,
    const std::function<bool()>& isCanceled, SageCafe24AccessToken& accessToken, QByteArray& outBody,
    SageCafe24TokenFailure& outTokenFailure, SageMallFetchErrorDto& outError) const
{
    SageMallHttpReply reply;
    if (!requestPage(buildUrl, isCanceled, accessToken, reply, outTokenFailure, outError)) {
        return false;
    }
    if (reply.m_isCanceled) {
        outError = mallAppError(SAGE_MALL_ERROR_CANCELED, SageMall::Cafe24);
        return false;
    }
    if (reply.m_status != SAGE_HTTP_OK) {
        outError = SageMallHttp::failureError(reply);
        return false;
    }
    outBody = reply.m_body;
    return true;
}

bool SageCafe24MallSalesSource::fetchOrdersCount(const SageCafe24PaymentDateRange& paymentDateRange,
                                                 const std::function<bool()>& isCanceled,
                                                 SageCafe24AccessToken& accessToken, qint64& outCount,
                                                 QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                                 SageMallFetchErrorDto& outError) const
{
    const QString query = ordersCountQuery(paymentDateRange);
    QByteArray body;
    SageCafe24TokenFailure tokenFailure = SageCafe24TokenFailure::None;
    if (!requestOkPage(
            [this, &query](const QString& mallId, QUrl& outUrl, QString& outUrlError) {
                if (!m_buildApiUrl(mallId, SAGE_CAFE24_ORDERS_COUNT_PATH, outUrl, outUrlError)) {
                    return false;
                }
                outUrl.setQuery(query);
                return true;
            },
            isCanceled, accessToken, body, tokenFailure, outError)) {
        return false;
    }
    if (!readOrdersCount(body, outCount, dataCheckNotes, outError)) {
        SageMallHttp::resolveResponseValueError(outError, body);
        return false;
    }
    return true;
}

bool SageCafe24MallSalesSource::fetchRangePages(const SageCafe24PaymentDateRange& paymentDateRange,
                                                const QDateTime& until, const SageCafe24OrderPlaces& orderPlaces,
                                                const std::function<bool()>& isCanceled,
                                                SageCafe24AccessToken& accessToken, QSet<QString>& seenOrderIds,
                                                QList<SageSalesDayDto>& days,
                                                QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                                SageMallFetchErrorDto& outError) const
{
    const qsizetype firstNoteIndex = dataCheckNotes.size();
    const QString rangeSubject = SAGE_MALL_DATA_CHECK_RANGE_SUBJECT_FORMAT.arg(
        paymentDateRange.m_from.toString(Qt::ISODate), paymentDateRange.m_to.toString(Qt::ISODate));
    qint64 expectedOrderCount = SAGE_CAFE24_MIN_ORDERS_COUNT;
    const bool isCountRead =
        fetchOrdersCount(paymentDateRange, isCanceled, accessToken, expectedOrderCount, dataCheckNotes, outError);
    setMallDataCheckSubject(dataCheckNotes, firstNoteIndex, rangeSubject);
    if (!isCountRead) {
        return false;
    }
    QSet<QString> receivedOrderIds;
    int offset = SAGE_CAFE24_ORDERS_FIRST_OFFSET;
    qsizetype orderCount = SAGE_CAFE24_ORDERS_COUNT_NONE;
    do {
        if (offset > SAGE_CAFE24_ORDERS_MAX_OFFSET) {
            outError = mallAppError(
                SAGE_CAFE24_ERROR_ORDERS_OFFSET,
                SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_CAFE24_QUERY_OFFSET, QString::number(offset)));
            return false;
        }
        const QString query = ordersQuery(paymentDateRange, offset);
        QByteArray body;
        SageCafe24TokenFailure tokenFailure = SageCafe24TokenFailure::None;
        if (!requestOkPage(
                [this, &query](const QString& mallId, QUrl& outUrl, QString& outUrlError) {
                    if (!m_buildApiUrl(mallId, SAGE_CAFE24_ORDERS_PATH, outUrl, outUrlError)) {
                        return false;
                    }
                    outUrl.setQuery(query);
                    return true;
                },
                isCanceled, accessToken, body, tokenFailure, outError)) {
            return false;
        }
        if (!addOrders(body, until, orderPlaces, seenOrderIds, receivedOrderIds, days, orderCount, dataCheckNotes,
                       outError)) {
            SageMallHttp::resolveResponseValueError(outError, body);
            return false;
        }
        offset += SAGE_CAFE24_ORDERS_PAGE_SIZE;
    } while (orderCount >= SAGE_CAFE24_ORDERS_PAGE_SIZE);
    if (receivedOrderIds.size() < expectedOrderCount) {
        SageMallDataCheckNoteDto note = mallDataCheckNote(
            SAGE_CAFE24_CHECK_ORDERS_COUNT,
            mallDataCheckValues({{SAGE_CAFE24_ORDERS_COUNT_KEY, QString::number(expectedOrderCount)},
                                 {SAGE_CAFE24_RECEIVED_ORDERS_KEY, QString::number(receivedOrderIds.size())}}));
        note.m_subject = rangeSubject;
        dataCheckNotes.append(note);
    }
    return true;
}

bool SageCafe24MallSalesSource::fetchVisitors(const QList<SageCafe24PaymentDateRange>& dateRanges,
                                              const std::function<bool()>& isCanceled,
                                              SageCafe24AccessToken& accessToken, QList<SageSalesDayDto>& days,
                                              QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                              SageMallFetchErrorDto& outError) const
{
    QList<SageSalesDayDto> visitorDays = days;
    for (const SageCafe24PaymentDateRange& dateRange : dateRanges) {
        for (QDate date = dateRange.m_from; date <= dateRange.m_to; date = date.addDays(SAGE_SALES_ONE_DAY)) {
            SageCafe24TokenFailure tokenFailure = SageCafe24TokenFailure::None;
            SageMallFetchErrorDto visitorsError;
            if (fetchVisitorDay(date, isCanceled, accessToken, visitorDays, tokenFailure, dataCheckNotes,
                                visitorsError)) {
                continue;
            }
            if (isCanceled()) {
                outError = mallAppError(SAGE_MALL_ERROR_CANCELED, SageMall::Cafe24);
                return false;
            }
            if (endsMallFetch(tokenFailure)) {
                outError = visitorsError;
                return false;
            }
            qCWarning(sageInfraLog).noquote() << SAGE_CAFE24_LOG_VISITORS_UNAVAILABLE.arg(
                date.toString(Qt::ISODate), SageMallHttp::detailMessage(visitorsError));
            return true;
        }
    }
    days = visitorDays;
    return true;
}

bool SageCafe24MallSalesSource::fetchVisitorDay(const QDate& date, const std::function<bool()>& isCanceled,
                                                SageCafe24AccessToken& accessToken, QList<SageSalesDayDto>& days,
                                                SageCafe24TokenFailure& outTokenFailure,
                                                QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                                SageMallFetchErrorDto& outError) const
{
    QByteArray body;
    if (!requestOkPage(
            [this, &date](const QString& mallId, QUrl& outUrl, QString&) {
                outUrl = m_buildAnalyticsApiUrl(SAGE_CAFE24_VISITORS_VIEW_PATH);
                outUrl.setQuery(visitorsQuery(mallId, date));
                return true;
            },
            isCanceled, accessToken, body, outTokenFailure, outError)) {
        return false;
    }
    if (!addVisitors(body, date, days, dataCheckNotes, outError)) {
        SageMallHttp::resolveResponseValueError(outError, body);
        return false;
    }
    return true;
}
