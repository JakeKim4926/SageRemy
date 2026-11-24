#include "infra/mall/SageCoupangMallSalesSource.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/mall/SageCoupangConnectionChecker.h"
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
#include <optional>
#include <utility>

namespace {

QString shownValue(const QJsonValue& value)
{
    return value.toVariant().toString();
}

bool readMoneyPart(const QJsonObject& money, const QString& moneyKey, const QString& partKey, double& outPart,
                   SageMallFetchErrorDto& outError)
{
    const QJsonValue value = money.value(partKey);
    if (!value.isDouble()) {
        outError =
            mallResponseValueError(SAGE_COUPANG_ERROR_AMOUNT,
                                   SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(
                                       SAGE_MALL_FIELD_PATH_FORMAT.arg(moneyKey, partKey), mallJsonValueText(value)));
        return false;
    }
    outPart = value.toDouble();
    return true;
}

void noteCurrency(const QJsonObject& object, const QString& key, const QString& shownKey,
                  QList<SageMallDataCheckNoteDto>& dataCheckNotes)
{
    const QJsonValue value = object.value(key);
    if (value.isUndefined() || value.isNull() || value == QJsonValue(SAGE_MALL_CURRENCY_KRW)) {
        return;
    }
    dataCheckNotes.append(mallDataCheckNote(SAGE_MALL_CHECK_CURRENCY.arg(SAGE_MALL_CURRENCY_KRW),
                                            mallDataCheckValues({{shownKey, shownValue(value)}})));
}

bool readMoney(const QJsonObject& object, const QString& key, double& outAmount,
               QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = object.value(key);
    if (!value.isObject()) {
        outError = mallResponseValueError(SAGE_COUPANG_ERROR_AMOUNT,
                                          SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(key, mallJsonValueText(value)));
        return false;
    }
    const QJsonObject money = value.toObject();
    double units = SAGE_SALES_EMPTY_VALUE;
    double nanos = SAGE_SALES_EMPTY_VALUE;
    if (!readMoneyPart(money, key, SAGE_COUPANG_KEY_UNITS, units, outError) ||
        !readMoneyPart(money, key, SAGE_COUPANG_KEY_NANOS, nanos, outError)) {
        return false;
    }
    noteCurrency(money, SAGE_COUPANG_KEY_CURRENCY_CODE,
                 SAGE_MALL_FIELD_PATH_FORMAT.arg(key, SAGE_COUPANG_KEY_CURRENCY_CODE), dataCheckNotes);
    if (units < SAGE_COUPANG_MIN_MONEY_UNITS) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_MALL_CHECK_NEGATIVE_AMOUNT,
                              mallDataCheckValues({{SAGE_MALL_FIELD_PATH_FORMAT.arg(key, SAGE_COUPANG_KEY_UNITS),
                                                    shownValue(money.value(SAGE_COUPANG_KEY_UNITS))}})));
    }
    if (nanos < SAGE_COUPANG_MIN_NANOS || nanos > SAGE_COUPANG_MAX_NANOS) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_COUPANG_CHECK_NANOS,
                              mallDataCheckValues({{SAGE_MALL_FIELD_PATH_FORMAT.arg(key, SAGE_COUPANG_KEY_NANOS),
                                                    shownValue(money.value(SAGE_COUPANG_KEY_NANOS))}})));
    }
    outAmount = units + nanos / SAGE_COUPANG_NANOS_PER_UNIT;
    return true;
}

bool readOptionalMoney(const QJsonObject& object, const QString& key, double& outAmount,
                       QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = object.value(key);
    if (value.isNull() || value.isUndefined()) {
        outAmount = SAGE_SALES_EMPTY_VALUE;
        return true;
    }
    return readMoney(object, key, outAmount, dataCheckNotes, outError);
}

bool readCount(const QJsonObject& object, const QString& key, double minimumCount, double& outCount,
               QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = object.value(key);
    if (!value.isDouble()) {
        outError = mallResponseValueError(SAGE_COUPANG_ERROR_COUNT,
                                          SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(key, mallJsonValueText(value)));
        return false;
    }
    if (!isMallJsonWholeNumber(value) || value.toDouble() < minimumCount) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_MALL_CHECK_QUANTITY, mallDataCheckValues({{key, shownValue(value)}})));
    }
    outCount = value.toDouble();
    return true;
}

bool readId(const QJsonObject& object, const QString& key, const QString& errorCause, QString& outId,
            SageMallFetchErrorDto& outError)
{
    const QJsonValue value = object.value(key);
    const bool isId = value.isDouble() || (value.isString() && !value.toString().isEmpty());
    if (!isId) {
        outError = mallResponseValueError(errorCause,
                                          SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(key, mallJsonValueText(value)));
        return false;
    }
    outId = value.toVariant().toString();
    return true;
}

bool addOrderItem(const QJsonObject& orderItem, SageSalesBinDto& bin, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                  SageMallFetchErrorDto& outError)
{
    double orderPrice = SAGE_SALES_EMPTY_VALUE;
    double discountPrice = SAGE_SALES_EMPTY_VALUE;
    double shippingCount = SAGE_SALES_EMPTY_VALUE;
    double cancelCount = SAGE_SALES_EMPTY_VALUE;
    double holdCountForCancel = SAGE_SALES_EMPTY_VALUE;
    if (!readMoney(orderItem, SAGE_COUPANG_KEY_ORDER_PRICE, orderPrice, dataCheckNotes, outError) ||
        !readOptionalMoney(orderItem, SAGE_COUPANG_KEY_DISCOUNT_PRICE, discountPrice, dataCheckNotes, outError) ||
        !readCount(orderItem, SAGE_COUPANG_KEY_SHIPPING_COUNT, SAGE_COUPANG_MIN_SHIPPING_COUNT, shippingCount,
                   dataCheckNotes, outError) ||
        !readCount(orderItem, SAGE_COUPANG_KEY_CANCEL_COUNT, SAGE_COUPANG_MIN_CANCEL_COUNT, cancelCount, dataCheckNotes,
                   outError) ||
        !readCount(orderItem, SAGE_COUPANG_KEY_HOLD_COUNT_FOR_CANCEL, SAGE_COUPANG_MIN_CANCEL_COUNT, holdCountForCancel,
                   dataCheckNotes, outError)) {
        return false;
    }
    const double canceledCount = cancelCount + holdCountForCancel;
    if (canceledCount > shippingCount) {
        dataCheckNotes.append(mallDataCheckNote(
            SAGE_COUPANG_CHECK_CANCELED_COUNT,
            mallDataCheckValues({{SAGE_COUPANG_CANCELED_COUNT_FIELD_FORMAT.arg(SAGE_COUPANG_KEY_CANCEL_COUNT,
                                                                               SAGE_COUPANG_KEY_HOLD_COUNT_FOR_CANCEL),
                                  QString::number(canceledCount)},
                                 {SAGE_COUPANG_KEY_SHIPPING_COUNT, QString::number(shippingCount)}})));
    }
    const double paymentAmount = orderPrice - discountPrice;
    if (paymentAmount < SAGE_COUPANG_MIN_PAYMENT_AMOUNT) {
        dataCheckNotes.append(mallDataCheckNote(
            SAGE_COUPANG_CHECK_PAYMENT_AMOUNT,
            mallDataCheckValues(
                {{SAGE_COUPANG_PAYMENT_FIELD_FORMAT.arg(SAGE_COUPANG_KEY_ORDER_PRICE, SAGE_COUPANG_KEY_DISCOUNT_PRICE),
                  QString::number(paymentAmount)}})));
    }
    bin.m_productOrders += SAGE_MALL_ONE_PRODUCT_ORDER;
    bin.m_paidProductAmount += paymentAmount;
    bin.m_refundedProductAmount += paymentAmount * refundedQuantityRatio(canceledCount, shippingCount);
    if (canceledCount >= shippingCount) {
        bin.m_refundedProductOrders += SAGE_MALL_ONE_PRODUCT_ORDER;
    }
    return true;
}

bool addOrderSheet(const QJsonObject& orderSheet, SageSalesBinDto& bin, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                   SageMallFetchErrorDto& outError)
{
    double shippingPrice = SAGE_SALES_EMPTY_VALUE;
    double remotePrice = SAGE_SALES_EMPTY_VALUE;
    if (!readMoney(orderSheet, SAGE_COUPANG_KEY_SHIPPING_PRICE, shippingPrice, dataCheckNotes, outError) ||
        !readOptionalMoney(orderSheet, SAGE_COUPANG_KEY_REMOTE_PRICE, remotePrice, dataCheckNotes, outError)) {
        return false;
    }
    const QJsonValue orderItemsValue = orderSheet.value(SAGE_COUPANG_KEY_ORDER_ITEMS);
    if (!orderItemsValue.isArray()) {
        outError = mallResponseValueError(SAGE_COUPANG_ERROR_ORDER_ITEMS,
                                          SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(
                                              SAGE_COUPANG_KEY_ORDER_ITEMS, mallJsonValueText(orderItemsValue)));
        return false;
    }
    const QJsonArray orderItems = orderItemsValue.toArray();
    for (qsizetype index = SAGE_FIRST_INDEX; index < orderItems.size(); ++index) {
        const QJsonValue orderItem = orderItems.at(index);
        if (!orderItem.isObject()) {
            outError = mallResponseValueError(
                SAGE_COUPANG_ERROR_NOT_OBJECT,
                SAGE_MALL_ERROR_KEY_INDEX_VALUE_DETAIL_FORMAT.arg(SAGE_COUPANG_KEY_ORDER_ITEMS, QString::number(index),
                                                                  mallJsonValueText(orderItem)));
            return false;
        }
        if (!addOrderItem(orderItem.toObject(), bin, dataCheckNotes, outError)) {
            return false;
        }
    }
    bin.m_shippingFee += shippingPrice + remotePrice;
    return true;
}

bool readRocketGrowthPaidAt(const QJsonObject& order, QDateTime& outPaidAt, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = order.value(SAGE_COUPANG_KEY_PAID_AT);
    if (!isMallJsonWholeNumber(value)) {
        outError = mallResponseValueError(
            SAGE_COUPANG_ERROR_RG_PAID_AT,
            SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_COUPANG_KEY_PAID_AT, mallJsonValueText(value)));
        return false;
    }
    const qint64 paidAtMs = value.toInteger(SAGE_COUPANG_RG_PAID_AT_UNREADABLE_MS);
    outPaidAt = paidAtMs >= SAGE_COUPANG_RG_MIN_PAID_AT_MS ? QDateTime::fromMSecsSinceEpoch(paidAtMs, kstTimeZone())
                                                           : QDateTime();
    return true;
}

bool addRocketGrowthItem(const QJsonObject& orderItem, SageSalesBinDto& bin,
                         QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError)
{
    const QJsonValue quantityValue = orderItem.value(SAGE_COUPANG_KEY_SALES_QUANTITY);
    if (!quantityValue.isDouble()) {
        outError = mallResponseValueError(SAGE_COUPANG_ERROR_RG_QUANTITY,
                                          SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(
                                              SAGE_COUPANG_KEY_SALES_QUANTITY, mallJsonValueText(quantityValue)));
        return false;
    }
    if (!isMallJsonWholeNumber(quantityValue) || quantityValue.toDouble() < SAGE_COUPANG_RG_MIN_SALES_QUANTITY) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_MALL_CHECK_QUANTITY,
                              mallDataCheckValues({{SAGE_COUPANG_KEY_SALES_QUANTITY, shownValue(quantityValue)}})));
    }
    const QJsonValue priceValue = orderItem.value(SAGE_COUPANG_KEY_UNIT_SALES_PRICE);
    bool isNumber = false;
    const double unitSalesPrice = priceValue.toString().toDouble(&isNumber);
    if (!priceValue.isString() || !isNumber || !std::isfinite(unitSalesPrice)) {
        outError = mallResponseValueError(SAGE_COUPANG_ERROR_RG_AMOUNT,
                                          SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_COUPANG_KEY_UNIT_SALES_PRICE,
                                                                                      mallJsonValueText(priceValue)));
        return false;
    }
    if (unitSalesPrice < SAGE_COUPANG_RG_MIN_UNIT_SALES_PRICE) {
        dataCheckNotes.append(
            mallDataCheckNote(SAGE_MALL_CHECK_NEGATIVE_AMOUNT,
                              mallDataCheckValues({{SAGE_COUPANG_KEY_UNIT_SALES_PRICE, shownValue(priceValue)}})));
    }
    noteCurrency(orderItem, SAGE_COUPANG_KEY_CURRENCY, SAGE_COUPANG_KEY_CURRENCY, dataCheckNotes);
    bin.m_productOrders += SAGE_MALL_ONE_PRODUCT_ORDER;
    bin.m_paidProductAmount += quantityValue.toDouble() * unitSalesPrice;
    return true;
}

bool addRocketGrowthOrder(const QJsonObject& order, const QString& orderId, QSet<QString>& seenOrderItemKeys,
                          SageSalesBinDto& bin, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                          SageMallFetchErrorDto& outError)
{
    const QJsonValue orderItemsValue = order.value(SAGE_COUPANG_KEY_ORDER_ITEMS);
    if (!orderItemsValue.isArray()) {
        outError = mallResponseValueError(SAGE_COUPANG_ERROR_RG_ORDER_ITEMS,
                                          SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(
                                              SAGE_COUPANG_KEY_ORDER_ITEMS, mallJsonValueText(orderItemsValue)));
        return false;
    }
    const QJsonArray orderItems = orderItemsValue.toArray();
    for (qsizetype index = SAGE_FIRST_INDEX; index < orderItems.size(); ++index) {
        const QJsonValue orderItemValue = orderItems.at(index);
        if (!orderItemValue.isObject()) {
            outError = mallResponseValueError(
                SAGE_COUPANG_ERROR_RG_NOT_OBJECT,
                SAGE_MALL_ERROR_KEY_INDEX_VALUE_DETAIL_FORMAT.arg(SAGE_COUPANG_KEY_ORDER_ITEMS, QString::number(index),
                                                                  mallJsonValueText(orderItemValue)));
            return false;
        }
        const QJsonObject orderItem = orderItemValue.toObject();
        QString vendorItemId;
        if (!readId(orderItem, SAGE_COUPANG_KEY_VENDOR_ITEM_ID, SAGE_COUPANG_ERROR_RG_ORDER_VALUE, vendorItemId,
                    outError)) {
            return false;
        }
        const QString orderItemKey = SAGE_COUPANG_RG_ORDER_ITEM_KEY_FORMAT.arg(orderId, vendorItemId);
        if (seenOrderItemKeys.contains(orderItemKey)) {
            continue;
        }
        if (!addRocketGrowthItem(orderItem, bin, dataCheckNotes, outError)) {
            return false;
        }
        seenOrderItemKeys.insert(orderItemKey);
    }
    return true;
}

SageMallDataCheckNoteDto repeatedNextTokenNote(const QString& requestLabel, const QString& nextToken)
{
    SageMallDataCheckNoteDto note = mallDataCheckNote(SAGE_COUPANG_CHECK_NEXT_TOKEN_REPEATED,
                                                      mallDataCheckValues({{SAGE_COUPANG_KEY_NEXT_TOKEN, nextToken}}));
    note.m_subject = requestLabel;
    return note;
}

bool readPaidAt(const QJsonObject& orderSheet, QDateTime& outPaidAt, SageMallFetchErrorDto& outError)
{
    const QJsonValue value = orderSheet.value(SAGE_COUPANG_KEY_PAID_AT);
    const QDateTime paidAt = QDateTime::fromString(value.toString(), Qt::ISODateWithMs);
    if (!value.isString() || !paidAt.isValid() || paidAt.timeSpec() == Qt::LocalTime) {
        outError = mallResponseValueError(
            SAGE_COUPANG_ERROR_PAID_AT,
            SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_COUPANG_KEY_PAID_AT, mallJsonValueText(value)));
        return false;
    }
    outPaidAt = paidAt;
    return true;
}

bool readResponseData(const QByteArray& body, const QString& responseError, QJsonObject& outResponse,
                      QJsonArray& outData, SageMallFetchErrorDto& outError)
{
    const QJsonDocument document = QJsonDocument::fromJson(body);
    if (!document.isObject()) {
        outError = SageMallHttp::responseError(responseError, QString(), body);
        return false;
    }
    const QJsonObject response = document.object();
    const QJsonValue code = response.value(SAGE_COUPANG_KEY_CODE);
    if (!SageCoupangConnectionChecker::isSuccessResponseCode(code)) {
        outError = SageMallHttp::responseError(
            SAGE_COUPANG_ERROR_RESPONSE_CODE,
            SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_COUPANG_KEY_CODE, mallJsonValueText(code)), body);
        return false;
    }
    const QJsonValue dataValue = response.value(SAGE_COUPANG_KEY_DATA);
    if (!dataValue.isArray()) {
        outError = SageMallHttp::responseError(responseError, QString(), body);
        return false;
    }
    outResponse = response;
    outData = dataValue.toArray();
    return true;
}

}

SageCoupangMallSalesSource::SageCoupangMallSalesSource(const QString& host, SageMallRequestLimiter& requestLimiter,
                                                       SageMallRequestLimiter& rocketGrowthRequestLimiter,
                                                       const SageMallSettingsRepository& settingsRepository,
                                                       const SageMallDataCheckLog& dataCheckLog)
    : m_host(host)
    , m_requestLimiter(requestLimiter)
    , m_rocketGrowthRequestLimiter(rocketGrowthRequestLimiter)
    , m_settingsRepository(settingsRepository)
    , m_dataCheckLog(dataCheckLog)
{
}

bool SageCoupangMallSalesSource::canProvideVisitors() const
{
    return false;
}

bool SageCoupangMallSalesSource::canDeductAllRefunds() const
{
    return false;
}

bool SageCoupangMallSalesSource::fetchHourlySales(const SageHourlySalesRequest& request,
                                                  const std::function<bool()>& isCanceled,
                                                  QList<SageSalesDayDto>& outDays,
                                                  SageMallFetchErrorDto& outError) const
{
    QList<SageMallDataCheckNoteDto> dataCheckNotes;
    const bool isFetched = fetchDays(request, isCanceled, outDays, dataCheckNotes, outError);
    m_dataCheckLog.append(SageMall::Coupang, dataCheckNotes);
    return isFetched;
}

bool SageCoupangMallSalesSource::fetchDays(const SageHourlySalesRequest& request,
                                           const std::function<bool()>& isCanceled, QList<SageSalesDayDto>& outDays,
                                           QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                           SageMallFetchErrorDto& outError) const
{
    outError = SageMallFetchErrorDto{};
    if (!request.m_until.isValid()) {
        outError = mallAppError(SAGE_MALL_ERROR_UNTIL_INVALID, SageMall::Coupang);
        return false;
    }
    SageCoupangCredentials credentials;
    if (!readCredentials(credentials, outError)) {
        return false;
    }
    QList<SageSalesDayDto> days = emptySalesDays(request.m_firstDate, request.m_lastDate);
    const QDate lastPaidDate = std::min(request.m_lastDate, request.m_until.toTimeZone(kstTimeZone()).date());
    QSet<QString> seenShipmentBoxIds;
    const QList<SageCoupangCreatedDateRange> ranges = createdDateRanges(request.m_firstDate, lastPaidDate);
    for (const SageCoupangCreatedDateRange& createdDateRange : ranges) {
        for (const QString& status : SAGE_COUPANG_ORDER_STATUSES) {
            if (!fetchStatusPages(credentials, createdDateRange, status, request.m_until, isCanceled,
                                  seenShipmentBoxIds, days, dataCheckNotes, outError)) {
                return false;
            }
        }
    }
    QSet<QString> seenOrderItemKeys;
    const QList<SageCoupangPaidDateRange> paidRanges = paidDateRanges(request.m_firstDate, lastPaidDate);
    for (const SageCoupangPaidDateRange& paidDateRange : paidRanges) {
        if (!fetchRocketGrowthPages(credentials, paidDateRange, request.m_until, isCanceled, seenOrderItemKeys, days,
                                    dataCheckNotes, outError)) {
            return false;
        }
    }
    outDays = days;
    return true;
}

QString SageCoupangMallSalesSource::ordersQuery(const SageCoupangCreatedDateRange& createdDateRange,
                                                const QString& status, const QString& nextToken)
{
    const QTimeZone kstZone = kstTimeZone();
    QList<std::pair<QString, QString>> fields = {
        {SAGE_COUPANG_QUERY_CREATED_AT_FROM,
         createdDateRange.m_from.startOfDay(kstZone).toString(SAGE_COUPANG_CREATED_AT_DATE_FORMAT)},
        {SAGE_COUPANG_QUERY_CREATED_AT_TO,
         createdDateRange.m_to.startOfDay(kstZone).toString(SAGE_COUPANG_CREATED_AT_DATE_FORMAT)},
        {SAGE_COUPANG_QUERY_STATUS, status},
        {SAGE_COUPANG_QUERY_MAX_PER_PAGE, QString::number(SAGE_COUPANG_ORDERS_PAGE_SIZE)}};
    if (!nextToken.isEmpty()) {
        fields.append(std::make_pair(SAGE_COUPANG_QUERY_NEXT_TOKEN, nextToken));
    }
    return QString::fromLatin1(SageMallHttp::formBody(fields));
}

QList<SageCoupangCreatedDateRange> SageCoupangMallSalesSource::createdDateRanges(const QDate& firstPaidDate,
                                                                                 const QDate& lastPaidDate)
{
    QList<SageCoupangCreatedDateRange> ranges;
    if (lastPaidDate < firstPaidDate) {
        return ranges;
    }
    QDate from = firstPaidDate.addDays(-SAGE_COUPANG_CREATED_AT_LEAD_DAYS);
    while (from <= lastPaidDate) {
        const QDate to = std::min(from.addDays(SAGE_COUPANG_CREATED_AT_MAX_SPAN_DAYS), lastPaidDate);
        ranges.append(SageCoupangCreatedDateRange{from, to});
        from = to.addDays(SAGE_SALES_ONE_DAY);
    }
    return ranges;
}

QString SageCoupangMallSalesSource::rocketGrowthQuery(const SageCoupangPaidDateRange& paidDateRange,
                                                      const QString& nextToken)
{
    QList<std::pair<QString, QString>> fields = {
        {SAGE_COUPANG_RG_QUERY_PAID_DATE_FROM, paidDateRange.m_from.toString(SAGE_COUPANG_RG_DATE_FORMAT)},
        {SAGE_COUPANG_RG_QUERY_PAID_DATE_TO,
         paidDateRange.m_to.addDays(SAGE_COUPANG_RG_PAID_DATE_TO_EXTRA_DAYS).toString(SAGE_COUPANG_RG_DATE_FORMAT)}};
    if (!nextToken.isEmpty()) {
        fields.append(std::make_pair(SAGE_COUPANG_QUERY_NEXT_TOKEN, nextToken));
    }
    return QString::fromLatin1(SageMallHttp::formBody(fields));
}

QList<SageCoupangPaidDateRange> SageCoupangMallSalesSource::paidDateRanges(const QDate& firstPaidDate,
                                                                           const QDate& lastPaidDate)
{
    QList<SageCoupangPaidDateRange> ranges;
    const int lastDayOffset =
        SAGE_COUPANG_RG_PAID_DATE_MAX_DAYS - SAGE_COUPANG_RG_PAID_DATE_TO_EXTRA_DAYS - SAGE_SALES_ONE_DAY;
    QDate from = firstPaidDate;
    while (from <= lastPaidDate) {
        const QDate to = std::min(from.addDays(lastDayOffset), lastPaidDate);
        ranges.append(SageCoupangPaidDateRange{from, to});
        from = to.addDays(SAGE_SALES_ONE_DAY);
    }
    return ranges;
}

bool SageCoupangMallSalesSource::addRocketGrowthOrders(const QByteArray& body, const QDateTime& until,
                                                       QSet<QString>& seenOrderItemKeys, QList<SageSalesDayDto>& days,
                                                       QString& outNextToken,
                                                       QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                                       SageMallFetchErrorDto& outError)
{
    QJsonObject response;
    QJsonArray orders;
    if (!readResponseData(body, SAGE_COUPANG_ERROR_RG_ORDERS_RESPONSE, response, orders, outError)) {
        return false;
    }
    for (qsizetype index = SAGE_FIRST_INDEX; index < orders.size(); ++index) {
        const QJsonValue orderValue = orders.at(index);
        if (!orderValue.isObject()) {
            outError = mallResponseValueError(
                SAGE_COUPANG_ERROR_RG_NOT_OBJECT,
                SAGE_MALL_ERROR_KEY_INDEX_VALUE_DETAIL_FORMAT.arg(SAGE_COUPANG_KEY_DATA, QString::number(index),
                                                                  mallJsonValueText(orderValue)));
            return false;
        }
        const QJsonObject order = orderValue.toObject();
        const QString shownOrderId = order.value(SAGE_COUPANG_KEY_ORDER_ID).toVariant().toString();
        QDateTime paidAt;
        if (!readRocketGrowthPaidAt(order, paidAt, outError)) {
            appendMallErrorDetail(outError, SAGE_MALL_ERROR_ORDER_ID_DETAIL_FORMAT.arg(shownOrderId));
            return false;
        }
        if (!paidAt.isValid()) {
            SageMallDataCheckNoteDto note = mallDataCheckNote(
                SAGE_COUPANG_CHECK_RG_PAID_AT,
                mallDataCheckValues({{SAGE_COUPANG_KEY_PAID_AT, shownValue(order.value(SAGE_COUPANG_KEY_PAID_AT))}}));
            note.m_subject = SAGE_MALL_ERROR_ORDER_ID_DETAIL_FORMAT.arg(shownOrderId);
            dataCheckNotes.append(note);
            continue;
        }
        const qsizetype dayIndex = salesDayIndex(days, paidAt.date());
        if (dayIndex == SAGE_INDEX_NONE || paidAt > dayWindowEnd(paidAt.date(), until)) {
            continue;
        }
        QString orderId;
        if (!readId(order, SAGE_COUPANG_KEY_ORDER_ID, SAGE_COUPANG_ERROR_RG_ORDER_VALUE, orderId, outError)) {
            return false;
        }
        const qsizetype firstNoteIndex = dataCheckNotes.size();
        const bool isOrderAdded =
            addRocketGrowthOrder(order, orderId, seenOrderItemKeys, days[dayIndex].m_hourBins[paidAt.time().hour()],
                                 dataCheckNotes, outError);
        setMallDataCheckSubject(dataCheckNotes, firstNoteIndex, SAGE_MALL_ERROR_ORDER_ID_DETAIL_FORMAT.arg(orderId));
        if (!isOrderAdded) {
            appendMallErrorDetail(outError, SAGE_MALL_ERROR_ORDER_ID_DETAIL_FORMAT.arg(orderId));
            return false;
        }
    }
    return readNextToken(response, outNextToken, outError);
}

bool SageCoupangMallSalesSource::addOrderSheets(const QByteArray& body, const QDateTime& until,
                                                QSet<QString>& seenShipmentBoxIds, QList<SageSalesDayDto>& days,
                                                QString& outNextToken, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                                SageMallFetchErrorDto& outError)
{
    QJsonObject response;
    QJsonArray orderSheets;
    if (!readResponseData(body, SAGE_COUPANG_ERROR_ORDERS_RESPONSE, response, orderSheets, outError)) {
        return false;
    }
    const QTimeZone kstZone = kstTimeZone();
    for (qsizetype index = SAGE_FIRST_INDEX; index < orderSheets.size(); ++index) {
        const QJsonValue orderSheetValue = orderSheets.at(index);
        if (!orderSheetValue.isObject()) {
            outError = mallResponseValueError(
                SAGE_COUPANG_ERROR_NOT_OBJECT,
                SAGE_MALL_ERROR_KEY_INDEX_VALUE_DETAIL_FORMAT.arg(SAGE_COUPANG_KEY_DATA, QString::number(index),
                                                                  mallJsonValueText(orderSheetValue)));
            return false;
        }
        const QJsonObject orderSheet = orderSheetValue.toObject();
        const QString shownShipmentBoxId = orderSheet.value(SAGE_COUPANG_KEY_SHIPMENT_BOX_ID).toVariant().toString();
        QDateTime paidAt;
        if (!readPaidAt(orderSheet, paidAt, outError)) {
            appendMallErrorDetail(outError, SAGE_COUPANG_ERROR_SHIPMENT_BOX_DETAIL_FORMAT.arg(shownShipmentBoxId));
            return false;
        }
        const QDateTime kstPaidAt = paidAt.toTimeZone(kstZone);
        const qsizetype dayIndex = salesDayIndex(days, kstPaidAt.date());
        if (dayIndex == SAGE_INDEX_NONE || paidAt > dayWindowEnd(kstPaidAt.date(), until)) {
            continue;
        }
        QString shipmentBoxId;
        if (!readId(orderSheet, SAGE_COUPANG_KEY_SHIPMENT_BOX_ID, SAGE_COUPANG_ERROR_SHIPMENT_BOX_ID, shipmentBoxId,
                    outError)) {
            return false;
        }
        if (seenShipmentBoxIds.contains(shipmentBoxId)) {
            continue;
        }
        const qsizetype firstNoteIndex = dataCheckNotes.size();
        const bool isOrderSheetAdded =
            addOrderSheet(orderSheet, days[dayIndex].m_hourBins[kstPaidAt.time().hour()], dataCheckNotes, outError);
        setMallDataCheckSubject(dataCheckNotes, firstNoteIndex,
                                SAGE_COUPANG_ERROR_SHIPMENT_BOX_DETAIL_FORMAT.arg(shipmentBoxId));
        if (!isOrderSheetAdded) {
            appendMallErrorDetail(outError, SAGE_COUPANG_ERROR_SHIPMENT_BOX_DETAIL_FORMAT.arg(shipmentBoxId));
            return false;
        }
        seenShipmentBoxIds.insert(shipmentBoxId);
    }
    return readNextToken(response, outNextToken, outError);
}

bool SageCoupangMallSalesSource::readNextToken(const QJsonObject& response, QString& outNextToken,
                                               SageMallFetchErrorDto& outError)
{
    const QJsonValue value = response.value(SAGE_COUPANG_KEY_NEXT_TOKEN);
    if (value.isUndefined() || value.isNull()) {
        outNextToken.clear();
        return true;
    }
    if (value.isString()) {
        outNextToken = value.toString();
        return true;
    }
    if (isMallJsonWholeNumber(value)) {
        outNextToken = value.toVariant().toString();
        return true;
    }
    outError = mallResponseValueError(
        SAGE_COUPANG_ERROR_NEXT_TOKEN,
        SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(SAGE_COUPANG_KEY_NEXT_TOKEN, mallJsonValueText(value)));
    return false;
}

bool SageCoupangMallSalesSource::readCredentials(SageCoupangCredentials& outCredentials,
                                                 SageMallFetchErrorDto& outError) const
{
    const std::optional<QString> vendorId = m_settingsRepository.credential(SageMall::Coupang, SAGE_MALL_KEY_VENDOR_ID);
    const std::optional<QString> accessKey =
        m_settingsRepository.credential(SageMall::Coupang, SAGE_MALL_KEY_ACCESS_KEY);
    const std::optional<QString> secretKey =
        m_settingsRepository.credential(SageMall::Coupang, SAGE_MALL_KEY_SECRET_KEY);
    if (!vendorId.has_value() || !accessKey.has_value() || !secretKey.has_value()) {
        outError = mallAppError(SAGE_MALL_ERROR_UNLINKED, SageMall::Coupang);
        return false;
    }
    outCredentials.m_vendorId = vendorId.value();
    outCredentials.m_accessKey = accessKey.value();
    outCredentials.m_secretKey = secretKey.value();
    return true;
}

SageMallHttpReply SageCoupangMallSalesSource::requestOrdersPage(const SageCoupangCredentials& credentials,
                                                                const QString& query,
                                                                const std::function<bool()>& isCanceled) const
{
    const QString path = SageCoupangConnectionChecker::ordersPath(credentials.m_vendorId);
    return SageMallHttp::get(
        [this, &credentials, &path, &query]() {
            return SageCoupangConnectionChecker::signedRequest(m_host, credentials, path, query);
        },
        SageMall::Coupang, m_requestLimiter, isCanceled);
}

bool SageCoupangMallSalesSource::fetchStatusPages(const SageCoupangCredentials& credentials,
                                                  const SageCoupangCreatedDateRange& createdDateRange,
                                                  const QString& status, const QDateTime& until,
                                                  const std::function<bool()>& isCanceled,
                                                  QSet<QString>& seenShipmentBoxIds, QList<SageSalesDayDto>& days,
                                                  QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                                  SageMallFetchErrorDto& outError) const
{
    QString nextToken;
    QSet<QString> sentNextTokens;
    int pageNumber = SAGE_COUPANG_FIRST_PAGE;
    do {
        sentNextTokens.insert(nextToken);
        const QString query = ordersQuery(createdDateRange, status, nextToken);
        const QString requestLabel = SAGE_COUPANG_ORDERS_REQUEST_LABEL_FORMAT.arg(
            SAGE_COUPANG_QUERY_STATUS, status, SAGE_COUPANG_QUERY_CREATED_AT_FROM,
            createdDateRange.m_from.toString(Qt::ISODate), SAGE_COUPANG_QUERY_CREATED_AT_TO,
            createdDateRange.m_to.toString(Qt::ISODate), QString::number(pageNumber));
        const SageMallHttpReply reply = requestOrdersPage(credentials, query, isCanceled);
        if (reply.m_isCanceled) {
            outError = mallAppError(SAGE_MALL_ERROR_CANCELED, SageMall::Coupang);
            return false;
        }
        if (reply.m_status != SAGE_HTTP_OK) {
            outError = SageMallHttp::failureError(reply);
            outError.m_request = requestLabel;
            return false;
        }
        QString pageNextToken;
        if (!addOrderSheets(reply.m_body, until, seenShipmentBoxIds, days, pageNextToken, dataCheckNotes, outError)) {
            SageMallHttp::resolveResponseValueError(outError, reply.m_body);
            outError.m_request = requestLabel;
            return false;
        }
        if (!pageNextToken.isEmpty() && sentNextTokens.contains(pageNextToken)) {
            dataCheckNotes.append(repeatedNextTokenNote(requestLabel, pageNextToken));
            return true;
        }
        nextToken = pageNextToken;
        ++pageNumber;
    } while (!nextToken.isEmpty());
    return true;
}

SageMallHttpReply SageCoupangMallSalesSource::requestRocketGrowthPage(const SageCoupangCredentials& credentials,
                                                                      const QString& query,
                                                                      const std::function<bool()>& isCanceled) const
{
    const QString path = SageCoupangConnectionChecker::rocketGrowthOrdersPath(credentials.m_vendorId);
    return SageMallHttp::get(
        [this, &credentials, &path, &query]() {
            return SageCoupangConnectionChecker::rocketGrowthRequest(m_host, credentials, path, query);
        },
        SageMall::Coupang, m_rocketGrowthRequestLimiter, isCanceled);
}

bool SageCoupangMallSalesSource::fetchRocketGrowthPages(const SageCoupangCredentials& credentials,
                                                        const SageCoupangPaidDateRange& paidDateRange,
                                                        const QDateTime& until, const std::function<bool()>& isCanceled,
                                                        QSet<QString>& seenOrderItemKeys, QList<SageSalesDayDto>& days,
                                                        QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                                        SageMallFetchErrorDto& outError) const
{
    QString nextToken;
    QSet<QString> sentNextTokens;
    int pageNumber = SAGE_COUPANG_FIRST_PAGE;
    do {
        sentNextTokens.insert(nextToken);
        const QString query = rocketGrowthQuery(paidDateRange, nextToken);
        const QString requestLabel = SAGE_COUPANG_RG_REQUEST_LABEL_FORMAT.arg(
            SAGE_COUPANG_RG_QUERY_PAID_DATE_FROM, paidDateRange.m_from.toString(SAGE_COUPANG_RG_DATE_FORMAT),
            SAGE_COUPANG_RG_QUERY_PAID_DATE_TO,
            paidDateRange.m_to.addDays(SAGE_COUPANG_RG_PAID_DATE_TO_EXTRA_DAYS).toString(SAGE_COUPANG_RG_DATE_FORMAT),
            QString::number(pageNumber));
        const SageMallHttpReply reply = requestRocketGrowthPage(credentials, query, isCanceled);
        if (reply.m_isCanceled) {
            outError = mallAppError(SAGE_MALL_ERROR_CANCELED, SageMall::Coupang);
            return false;
        }
        if (reply.m_status != SAGE_HTTP_OK) {
            outError = SageMallHttp::failureError(reply);
            outError.m_kind = SageMallErrorKind::RocketGrowth;
            outError.m_request = requestLabel;
            return false;
        }
        QString pageNextToken;
        if (!addRocketGrowthOrders(reply.m_body, until, seenOrderItemKeys, days, pageNextToken, dataCheckNotes,
                                   outError)) {
            SageMallHttp::resolveResponseValueError(outError, reply.m_body);
            outError.m_kind = SageMallErrorKind::RocketGrowth;
            outError.m_request = requestLabel;
            return false;
        }
        if (!pageNextToken.isEmpty() && sentNextTokens.contains(pageNextToken)) {
            dataCheckNotes.append(repeatedNextTokenNote(requestLabel, pageNextToken));
            return true;
        }
        nextToken = pageNextToken;
        ++pageNumber;
    } while (!nextToken.isEmpty());
    return true;
}
