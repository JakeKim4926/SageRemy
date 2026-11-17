#include "infra/mall/SageCoupangMallSalesSource.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/mall/SageCoupangConnectionChecker.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"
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

bool readMoneyPart(const QJsonObject& money, const QString& moneyKey, const QString& partKey, double& outPart,
                   QString& outError)
{
    const QJsonValue value = money.value(partKey);
    if (!value.isDouble()) {
        outError = SAGE_COUPANG_ERROR_AMOUNT.arg(SAGE_MALL_FIELD_PATH_FORMAT.arg(moneyKey, partKey),
                                                 value.toVariant().toString());
        return false;
    }
    outPart = value.toDouble();
    return true;
}

bool readMoney(const QJsonObject& object, const QString& key, double& outAmount, QString& outError)
{
    const QJsonValue value = object.value(key);
    if (!value.isObject()) {
        outError = SAGE_COUPANG_ERROR_AMOUNT.arg(key, value.toVariant().toString());
        return false;
    }
    const QJsonObject money = value.toObject();
    double units = SAGE_SALES_EMPTY_VALUE;
    double nanos = SAGE_SALES_EMPTY_VALUE;
    if (!readMoneyPart(money, key, SAGE_COUPANG_KEY_UNITS, units, outError) ||
        !readMoneyPart(money, key, SAGE_COUPANG_KEY_NANOS, nanos, outError)) {
        return false;
    }
    outAmount = units + nanos / SAGE_COUPANG_NANOS_PER_UNIT;
    return true;
}

bool readOptionalMoney(const QJsonObject& object, const QString& key, double& outAmount, QString& outError)
{
    const QJsonValue value = object.value(key);
    if (value.isNull() || value.isUndefined()) {
        outAmount = SAGE_SALES_EMPTY_VALUE;
        return true;
    }
    return readMoney(object, key, outAmount, outError);
}

bool readCount(const QJsonObject& object, const QString& key, double minimumCount, double& outCount, QString& outError)
{
    const QJsonValue value = object.value(key);
    if (!value.isDouble() || value.toDouble() < minimumCount) {
        outError = SAGE_COUPANG_ERROR_COUNT.arg(key, value.toVariant().toString());
        return false;
    }
    outCount = value.toDouble();
    return true;
}

bool addOrderItem(const QJsonObject& orderItem, SageSalesBinDto& bin, QString& outError)
{
    double orderPrice = SAGE_SALES_EMPTY_VALUE;
    double discountPrice = SAGE_SALES_EMPTY_VALUE;
    double shippingCount = SAGE_SALES_EMPTY_VALUE;
    double cancelCount = SAGE_SALES_EMPTY_VALUE;
    double holdCountForCancel = SAGE_SALES_EMPTY_VALUE;
    if (!readMoney(orderItem, SAGE_COUPANG_KEY_ORDER_PRICE, orderPrice, outError) ||
        !readOptionalMoney(orderItem, SAGE_COUPANG_KEY_DISCOUNT_PRICE, discountPrice, outError) ||
        !readCount(orderItem, SAGE_COUPANG_KEY_SHIPPING_COUNT, SAGE_COUPANG_MIN_SHIPPING_COUNT, shippingCount,
                   outError) ||
        !readCount(orderItem, SAGE_COUPANG_KEY_CANCEL_COUNT, SAGE_COUPANG_MIN_CANCEL_COUNT, cancelCount, outError) ||
        !readCount(orderItem, SAGE_COUPANG_KEY_HOLD_COUNT_FOR_CANCEL, SAGE_COUPANG_MIN_CANCEL_COUNT, holdCountForCancel,
                   outError)) {
        return false;
    }
    const double canceledCount = cancelCount + holdCountForCancel;
    if (canceledCount > shippingCount) {
        outError = SAGE_COUPANG_ERROR_CANCELED_COUNT.arg(
            SAGE_COUPANG_CANCELED_COUNT_FIELD_FORMAT.arg(SAGE_COUPANG_KEY_CANCEL_COUNT,
                                                         SAGE_COUPANG_KEY_HOLD_COUNT_FOR_CANCEL),
            QString::number(canceledCount), SAGE_COUPANG_KEY_SHIPPING_COUNT, QString::number(shippingCount));
        return false;
    }
    const double paymentAmount = orderPrice - discountPrice;
    bin.m_productOrders += SAGE_MALL_ONE_PRODUCT_ORDER;
    bin.m_paidProductAmount += paymentAmount;
    bin.m_refundedProductAmount += paymentAmount * canceledCount / shippingCount;
    if (canceledCount >= shippingCount) {
        bin.m_refundedProductOrders += SAGE_MALL_ONE_PRODUCT_ORDER;
    }
    return true;
}

bool addOrderSheet(const QJsonObject& orderSheet, const QString& shipmentBoxId, SageSalesBinDto& bin, QString& outError)
{
    double shippingPrice = SAGE_SALES_EMPTY_VALUE;
    double remotePrice = SAGE_SALES_EMPTY_VALUE;
    if (!readMoney(orderSheet, SAGE_COUPANG_KEY_SHIPPING_PRICE, shippingPrice, outError) ||
        !readOptionalMoney(orderSheet, SAGE_COUPANG_KEY_REMOTE_PRICE, remotePrice, outError)) {
        return false;
    }
    const QJsonValue orderItemsValue = orderSheet.value(SAGE_COUPANG_KEY_ORDER_ITEMS);
    if (!orderItemsValue.isArray()) {
        outError = SAGE_COUPANG_ERROR_ORDER_ITEMS.arg(shipmentBoxId);
        return false;
    }
    const QJsonArray orderItems = orderItemsValue.toArray();
    for (const QJsonValue& orderItem : orderItems) {
        if (!addOrderItem(orderItem.toObject(), bin, outError)) {
            return false;
        }
    }
    bin.m_shippingFee += shippingPrice + remotePrice;
    return true;
}

bool readRocketGrowthText(const QJsonObject& object, const QString& key, QString& outText, QString& outError)
{
    const QString text = object.value(key).toVariant().toString();
    if (text.isEmpty()) {
        outError = SAGE_COUPANG_ERROR_RG_ORDER_VALUE.arg(key, text);
        return false;
    }
    outText = text;
    return true;
}

bool readRocketGrowthPaidAt(const QJsonObject& order, QDateTime& outPaidAt, QString& outError)
{
    const QJsonValue value = order.value(SAGE_COUPANG_KEY_PAID_AT);
    if (!value.isDouble()) {
        outError = SAGE_COUPANG_ERROR_RG_PAID_AT.arg(SAGE_COUPANG_KEY_PAID_AT, value.toVariant().toString());
        return false;
    }
    outPaidAt = QDateTime::fromMSecsSinceEpoch(value.toInteger(), kstTimeZone());
    return true;
}

bool addRocketGrowthItem(const QJsonObject& orderItem, SageSalesBinDto& bin, QString& outError)
{
    const QJsonValue quantityValue = orderItem.value(SAGE_COUPANG_KEY_SALES_QUANTITY);
    if (!quantityValue.isDouble() || quantityValue.toDouble() < SAGE_COUPANG_RG_MIN_SALES_QUANTITY) {
        outError =
            SAGE_COUPANG_ERROR_RG_QUANTITY.arg(SAGE_COUPANG_KEY_SALES_QUANTITY, quantityValue.toVariant().toString());
        return false;
    }
    const QJsonValue priceValue = orderItem.value(SAGE_COUPANG_KEY_UNIT_SALES_PRICE);
    bool isNumber = false;
    const double unitSalesPrice = priceValue.toString().toDouble(&isNumber);
    if (!priceValue.isString() || !isNumber || !std::isfinite(unitSalesPrice) ||
        unitSalesPrice < SAGE_COUPANG_RG_MIN_UNIT_SALES_PRICE) {
        outError =
            SAGE_COUPANG_ERROR_RG_AMOUNT.arg(SAGE_COUPANG_KEY_UNIT_SALES_PRICE, priceValue.toVariant().toString());
        return false;
    }
    bin.m_productOrders += SAGE_MALL_ONE_PRODUCT_ORDER;
    bin.m_paidProductAmount += quantityValue.toDouble() * unitSalesPrice;
    return true;
}

bool addRocketGrowthOrder(const QJsonObject& order, const QString& orderId, QSet<QString>& seenOrderItemKeys,
                          SageSalesBinDto& bin, QString& outError)
{
    const QJsonValue orderItemsValue = order.value(SAGE_COUPANG_KEY_ORDER_ITEMS);
    if (!orderItemsValue.isArray()) {
        outError = SAGE_COUPANG_ERROR_RG_ORDER_ITEMS.arg(orderId);
        return false;
    }
    const QJsonArray orderItems = orderItemsValue.toArray();
    for (const QJsonValue& orderItemValue : orderItems) {
        const QJsonObject orderItem = orderItemValue.toObject();
        QString vendorItemId;
        if (!readRocketGrowthText(orderItem, SAGE_COUPANG_KEY_VENDOR_ITEM_ID, vendorItemId, outError)) {
            return false;
        }
        const QString orderItemKey = SAGE_COUPANG_RG_ORDER_ITEM_KEY_FORMAT.arg(orderId, vendorItemId);
        if (seenOrderItemKeys.contains(orderItemKey)) {
            continue;
        }
        if (!addRocketGrowthItem(orderItem, bin, outError)) {
            return false;
        }
        seenOrderItemKeys.insert(orderItemKey);
    }
    return true;
}

bool readPaidAt(const QJsonObject& orderSheet, QDateTime& outPaidAt, QString& outError)
{
    const QString paidAtText = orderSheet.value(SAGE_COUPANG_KEY_PAID_AT).toString();
    const QDateTime paidAt = QDateTime::fromString(paidAtText, Qt::ISODateWithMs);
    if (!paidAt.isValid() || paidAt.timeSpec() == Qt::LocalTime) {
        outError = SAGE_COUPANG_ERROR_PAID_AT.arg(paidAtText);
        return false;
    }
    outPaidAt = paidAt;
    return true;
}

}

SageCoupangMallSalesSource::SageCoupangMallSalesSource(const QString& host, SageMallRequestLimiter& requestLimiter,
                                                       SageMallRequestLimiter& rocketGrowthRequestLimiter,
                                                       const SageMallSettingsRepository& settingsRepository)
    : m_host(host)
    , m_requestLimiter(requestLimiter)
    , m_rocketGrowthRequestLimiter(rocketGrowthRequestLimiter)
    , m_settingsRepository(settingsRepository)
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
                                                  QList<SageSalesDayDto>& outDays, SageMallErrorKind& outErrorKind,
                                                  QString& outError) const
{
    outErrorKind = SageMallErrorKind::Connection;
    if (!request.m_until.isValid()) {
        outError = SAGE_MALL_ERROR_UNTIL_INVALID.arg(mallSectionName(SageMall::Coupang));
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
                                  seenShipmentBoxIds, days, outError)) {
                return false;
            }
        }
    }
    QSet<QString> seenOrderItemKeys;
    const QList<SageCoupangPaidDateRange> paidRanges = paidDateRanges(request.m_firstDate, lastPaidDate);
    for (const SageCoupangPaidDateRange& paidDateRange : paidRanges) {
        if (!fetchRocketGrowthPages(credentials, paidDateRange, request.m_until, isCanceled, seenOrderItemKeys, days,
                                    outErrorKind, outError)) {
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
                                                       QString& outNextToken, QString& outError)
{
    const QJsonDocument document = QJsonDocument::fromJson(body);
    const QJsonValue dataValue = document.object().value(SAGE_COUPANG_KEY_DATA);
    if (!document.isObject() || !dataValue.isArray()) {
        outError =
            SAGE_COUPANG_ERROR_RG_ORDERS_RESPONSE.arg(QString::fromUtf8(body).left(SAGE_MALL_CONNECTION_BODY_PREVIEW));
        return false;
    }
    const QJsonArray orders = dataValue.toArray();
    for (const QJsonValue& orderValue : orders) {
        const QJsonObject order = orderValue.toObject();
        QDateTime paidAt;
        if (!readRocketGrowthPaidAt(order, paidAt, outError)) {
            return false;
        }
        const qsizetype dayIndex = salesDayIndex(days, paidAt.date());
        if (dayIndex == SAGE_INDEX_NONE || paidAt > dayWindowEnd(paidAt.date(), until)) {
            continue;
        }
        QString orderId;
        if (!readRocketGrowthText(order, SAGE_COUPANG_KEY_ORDER_ID, orderId, outError) ||
            !addRocketGrowthOrder(order, orderId, seenOrderItemKeys, days[dayIndex].m_hourBins[paidAt.time().hour()],
                                  outError)) {
            return false;
        }
    }
    outNextToken = document.object().value(SAGE_COUPANG_KEY_NEXT_TOKEN).toVariant().toString();
    return true;
}

bool SageCoupangMallSalesSource::addOrderSheets(const QByteArray& body, const QDateTime& until,
                                                QSet<QString>& seenShipmentBoxIds, QList<SageSalesDayDto>& days,
                                                QString& outNextToken, QString& outError)
{
    const QJsonDocument document = QJsonDocument::fromJson(body);
    const QJsonValue dataValue = document.object().value(SAGE_COUPANG_KEY_DATA);
    if (!document.isObject() || !dataValue.isArray()) {
        outError =
            SAGE_COUPANG_ERROR_ORDERS_RESPONSE.arg(QString::fromUtf8(body).left(SAGE_MALL_CONNECTION_BODY_PREVIEW));
        return false;
    }
    const QTimeZone kstZone = kstTimeZone();
    const QJsonArray orderSheets = dataValue.toArray();
    for (const QJsonValue& orderSheetValue : orderSheets) {
        const QJsonObject orderSheet = orderSheetValue.toObject();
        QDateTime paidAt;
        if (!readPaidAt(orderSheet, paidAt, outError)) {
            return false;
        }
        const QDateTime kstPaidAt = paidAt.toTimeZone(kstZone);
        const qsizetype dayIndex = salesDayIndex(days, kstPaidAt.date());
        if (dayIndex == SAGE_INDEX_NONE || paidAt > dayWindowEnd(kstPaidAt.date(), until)) {
            continue;
        }
        const QString shipmentBoxId = orderSheet.value(SAGE_COUPANG_KEY_SHIPMENT_BOX_ID).toVariant().toString();
        if (shipmentBoxId.isEmpty()) {
            outError = SAGE_COUPANG_ERROR_SHIPMENT_BOX_ID.arg(SAGE_COUPANG_KEY_SHIPMENT_BOX_ID, shipmentBoxId);
            return false;
        }
        if (seenShipmentBoxIds.contains(shipmentBoxId)) {
            continue;
        }
        if (!addOrderSheet(orderSheet, shipmentBoxId, days[dayIndex].m_hourBins[kstPaidAt.time().hour()], outError)) {
            return false;
        }
        seenShipmentBoxIds.insert(shipmentBoxId);
    }
    outNextToken = document.object().value(SAGE_COUPANG_KEY_NEXT_TOKEN).toVariant().toString();
    return true;
}

bool SageCoupangMallSalesSource::readCredentials(SageCoupangCredentials& outCredentials, QString& outError) const
{
    const std::optional<QString> vendorId = m_settingsRepository.credential(SageMall::Coupang, SAGE_MALL_KEY_VENDOR_ID);
    const std::optional<QString> accessKey =
        m_settingsRepository.credential(SageMall::Coupang, SAGE_MALL_KEY_ACCESS_KEY);
    const std::optional<QString> secretKey =
        m_settingsRepository.credential(SageMall::Coupang, SAGE_MALL_KEY_SECRET_KEY);
    if (!vendorId.has_value() || !accessKey.has_value() || !secretKey.has_value()) {
        outError = SAGE_MALL_ERROR_UNLINKED.arg(mallSectionName(SageMall::Coupang));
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
                                                  QString& outError) const
{
    QString nextToken;
    do {
        const QString query = ordersQuery(createdDateRange, status, nextToken);
        const SageMallHttpReply reply = requestOrdersPage(credentials, query, isCanceled);
        if (reply.m_isCanceled) {
            outError = SAGE_MALL_ERROR_CANCELED.arg(mallSectionName(SageMall::Coupang));
            return false;
        }
        if (reply.m_status != SAGE_HTTP_OK) {
            outError = SageMallHttp::failureMessage(reply);
            return false;
        }
        if (!addOrderSheets(reply.m_body, until, seenShipmentBoxIds, days, nextToken, outError)) {
            return false;
        }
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
                                                        SageMallErrorKind& outErrorKind, QString& outError) const
{
    QString nextToken;
    do {
        const QString query = rocketGrowthQuery(paidDateRange, nextToken);
        const SageMallHttpReply reply = requestRocketGrowthPage(credentials, query, isCanceled);
        if (reply.m_isCanceled) {
            outError = SAGE_MALL_ERROR_CANCELED.arg(mallSectionName(SageMall::Coupang));
            return false;
        }
        if (reply.m_status != SAGE_HTTP_OK) {
            outErrorKind = SageMallErrorKind::RocketGrowth;
            outError = SageMallHttp::failureMessage(reply);
            return false;
        }
        if (!addRocketGrowthOrders(reply.m_body, until, seenOrderItemKeys, days, nextToken, outError)) {
            outErrorKind = SageMallErrorKind::RocketGrowth;
            return false;
        }
    } while (!nextToken.isEmpty());
    return true;
}
