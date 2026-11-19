#include "infra/mall/SageCoupangApiProbe.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "infra/mall/SageCoupangConnectionChecker.h"
#include "infra/mall/SageCoupangMallSalesSource.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QNetworkRequest>
#include <QSet>
#include <QStringList>
#include <QTimeZone>

#include <functional>
#include <optional>
#include <utility>

namespace {

QString ordersLabel(const QString& status, int maxPerPage)
{
    return SAGE_COUPANG_PROBE_LABEL_ORDERS.arg(SAGE_COUPANG_QUERY_STATUS, status, SAGE_COUPANG_QUERY_MAX_PER_PAGE,
                                               QString::number(maxPerPage));
}

bool probeOrderSheets(const QString& host, const SageCoupangCredentials& credentials, const QDate& createdDate,
                      const QString& status, int maxPerPage, const QString& label, SageMallRequestLimiter& limiter,
                      const std::function<bool()>& isCanceled, SageMallProbeReport& report,
                      QJsonValue& outFirstOrderSheet)
{
    const QString path = SageCoupangConnectionChecker::ordersPath(credentials.m_vendorId);
    const QString query = SageCoupangApiProbe::ordersQuery(createdDate, status, maxPerPage);
    const std::function<QNetworkRequest()> buildRequest = [&host, &credentials, &path, &query]() {
        return SageCoupangConnectionChecker::signedRequest(host, credentials, path, query);
    };
    const SageMallHttpReply reply = SageMallHttp::get(buildRequest, SageMall::Coupang, limiter, isCanceled);
    if (reply.m_isCanceled) {
        return false;
    }
    const SageCoupangProbePage page = SageCoupangApiProbe::readPage(reply.m_body, createdDate);
    const QString summary =
        SAGE_COUPANG_PROBE_PAGE_FORMAT.arg(QString::number(page.m_count), SAGE_COUPANG_KEY_NEXT_TOKEN,
                                           page.m_hasNextToken ? SAGE_MALL_PROBE_PRESENT : SAGE_MALL_PROBE_NONE,
                                           SAGE_COUPANG_KEY_ORDERED_AT, QString::number(page.m_orderedAtInWindowCount),
                                           SAGE_COUPANG_KEY_PAID_AT, QString::number(page.m_paidAtInWindowCount));
    report.addReply(label, reply, summary);
    if (SageMallHttp::isSuccessStatus(reply.m_status) && !outFirstOrderSheet.isObject() &&
        page.m_firstOrderSheet.isObject()) {
        outFirstOrderSheet = page.m_firstOrderSheet;
    }
    return true;
}

struct SageCoupangProbeOrderIds
{
    QSet<QString> m_orderIds{};
    bool m_isComplete = true;
};

QString pageLabel(const QString& label, int pageNumber)
{
    if (pageNumber == SAGE_COUPANG_PROBE_FIRST_PAGE) {
        return label;
    }
    return SAGE_COUPANG_PROBE_PAGE_LABEL_FORMAT.arg(label, QString::number(pageNumber));
}

QString rocketGrowthRequestLabel(const QDate& paidDateFrom, const QDate& paidDateTo, const QString& shape)
{
    const QString rocketGrowthLabel =
        SAGE_COUPANG_PROBE_LABEL_RG.arg(SAGE_COUPANG_RG_QUERY_PAID_DATE_FROM, SAGE_COUPANG_RG_QUERY_PAID_DATE_TO);
    return SAGE_COUPANG_PROBE_RG_REQUEST_LABEL_FORMAT.arg(
        rocketGrowthLabel, SAGE_COUPANG_RG_QUERY_PAID_DATE_FROM, paidDateFrom.toString(SAGE_COUPANG_RG_DATE_FORMAT),
        SAGE_COUPANG_RG_QUERY_PAID_DATE_TO, paidDateTo.toString(SAGE_COUPANG_RG_DATE_FORMAT), shape);
}

bool hasOrdersArray(const QByteArray& body)
{
    return QJsonDocument::fromJson(body).object().value(SAGE_COUPANG_KEY_DATA).isArray();
}

QString paidDateCountsText(const QJsonArray& orders)
{
    const QTimeZone kstZone = kstTimeZone();
    QMap<QDate, int> paidDateCounts;
    int unreadableCount = SAGE_MALL_PROBE_COUNT_NONE;
    for (const QJsonValue& order : orders) {
        const QJsonValue paidAt = order.toObject().value(SAGE_COUPANG_KEY_PAID_AT);
        if (!paidAt.isDouble()) {
            ++unreadableCount;
            continue;
        }
        ++paidDateCounts[QDateTime::fromMSecsSinceEpoch(paidAt.toInteger(), kstZone).date()];
    }
    QStringList counts;
    const QList<QDate> paidDates = paidDateCounts.keys();
    for (const QDate& paidDate : paidDates) {
        counts.append(SAGE_COUPANG_PROBE_RG_PAID_DATE_COUNT_FORMAT.arg(
            paidDate.toString(Qt::ISODate), QString::number(paidDateCounts.value(paidDate))));
    }
    if (unreadableCount > SAGE_MALL_PROBE_COUNT_NONE) {
        counts.append(SAGE_COUPANG_PROBE_RG_PAID_DATE_COUNT_FORMAT.arg(SAGE_COUPANG_PROBE_RG_PAID_AT_UNREADABLE,
                                                                       QString::number(unreadableCount)));
    }
    return counts.isEmpty() ? SAGE_MALL_PROBE_NONE : counts.join(SAGE_MALL_PROBE_LIST_SEPARATOR);
}

QString zeroLinesText(const QString& summary, const QJsonArray& orders)
{
    int zeroQuantityCount = SAGE_MALL_PROBE_COUNT_NONE;
    int zeroPriceCount = SAGE_MALL_PROBE_COUNT_NONE;
    for (const QJsonValue& order : orders) {
        const QJsonArray orderItems = order.toObject().value(SAGE_COUPANG_KEY_ORDER_ITEMS).toArray();
        for (const QJsonValue& orderItem : orderItems) {
            const QJsonObject item = orderItem.toObject();
            const QJsonValue quantity = item.value(SAGE_COUPANG_KEY_SALES_QUANTITY);
            if (quantity.isDouble() && quantity.toDouble() == SAGE_COUPANG_PROBE_ZERO_VALUE) {
                ++zeroQuantityCount;
            }
            bool isNumber = false;
            const double unitSalesPrice = item.value(SAGE_COUPANG_KEY_UNIT_SALES_PRICE).toString().toDouble(&isNumber);
            if (isNumber && unitSalesPrice == SAGE_COUPANG_PROBE_ZERO_VALUE) {
                ++zeroPriceCount;
            }
        }
    }
    return SAGE_COUPANG_PROBE_RG_ZERO_LINES_FORMAT.arg(
        summary, SAGE_COUPANG_KEY_SALES_QUANTITY, QString::number(zeroQuantityCount), SAGE_COUPANG_KEY_UNIT_SALES_PRICE,
        QString::number(zeroPriceCount));
}

int repeatedOrderItemKeyCount(const QJsonArray& orders)
{
    QSet<QString> orderItemKeys;
    int repeatedCount = SAGE_MALL_PROBE_COUNT_NONE;
    for (const QJsonValue& order : orders) {
        const QJsonObject orderObject = order.toObject();
        const QString orderId = orderObject.value(SAGE_COUPANG_KEY_ORDER_ID).toVariant().toString();
        const QJsonArray orderItems = orderObject.value(SAGE_COUPANG_KEY_ORDER_ITEMS).toArray();
        for (const QJsonValue& orderItem : orderItems) {
            const QString vendorItemId =
                orderItem.toObject().value(SAGE_COUPANG_KEY_VENDOR_ITEM_ID).toVariant().toString();
            const QString orderItemKey = SAGE_COUPANG_RG_ORDER_ITEM_KEY_FORMAT.arg(orderId, vendorItemId);
            if (orderItemKeys.contains(orderItemKey)) {
                ++repeatedCount;
                continue;
            }
            orderItemKeys.insert(orderItemKey);
        }
    }
    return repeatedCount;
}

bool probeRocketGrowthOrders(const QString& host, const SageCoupangCredentials& credentials, const QString& label,
                             const std::function<QString(const QString&)>& buildQuery,
                             SageMallRequestLimiter& rocketGrowthLimiter, const std::function<bool()>& isCanceled,
                             SageMallProbeReport& report, SageCoupangProbeOrderIds& outOrderIds,
                             QJsonValue& outFirstOrder)
{
    const QString path = SageCoupangConnectionChecker::rocketGrowthOrdersPath(credentials.m_vendorId);
    QString nextToken;
    QSet<QString> sentNextTokens;
    int pageNumber = SAGE_COUPANG_PROBE_FIRST_PAGE;
    do {
        sentNextTokens.insert(nextToken);
        const QString query = buildQuery(nextToken);
        const std::function<QNetworkRequest()> buildRequest = [&host, &credentials, &path, &query]() {
            return SageCoupangConnectionChecker::rocketGrowthRequest(host, credentials, path, query);
        };
        const SageMallHttpReply reply =
            SageMallHttp::get(buildRequest, SageMall::Coupang, rocketGrowthLimiter, isCanceled);
        if (reply.m_isCanceled) {
            return false;
        }
        report.addReply(pageLabel(label, pageNumber), reply, SageCoupangApiProbe::rocketGrowthSummary(reply.m_body));
        if (!SageMallHttp::isSuccessStatus(reply.m_status) || !hasOrdersArray(reply.m_body)) {
            outOrderIds.m_isComplete = false;
            return true;
        }
        if (!outFirstOrder.isObject()) {
            outFirstOrder = SageCoupangApiProbe::firstOrder(reply.m_body);
        }
        outOrderIds.m_orderIds.unite(SageCoupangApiProbe::orderIds(reply.m_body));
        const QString pageNextToken = SageCoupangApiProbe::nextToken(reply.m_body);
        if (!pageNextToken.isEmpty() && sentNextTokens.contains(pageNextToken)) {
            report.addLine(pageLabel(label, pageNumber),
                           SageSalesFormatter::joinedErrorText(SAGE_COUPANG_ERROR_NEXT_TOKEN_REPEATED,
                                                               SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(
                                                                   SAGE_COUPANG_KEY_NEXT_TOKEN, pageNextToken)));
            outOrderIds.m_isComplete = false;
            return true;
        }
        nextToken = pageNextToken;
        ++pageNumber;
    } while (!nextToken.isEmpty());
    return true;
}

bool collectOrderSheetOrderIds(const QString& host, const SageCoupangCredentials& credentials,
                               const SageCoupangCreatedDateRange& createdDateRange, SageMallRequestLimiter& limiter,
                               const std::function<bool()>& isCanceled, SageMallProbeReport& report,
                               SageCoupangProbeOrderIds& outOrderIds)
{
    const QString path = SageCoupangConnectionChecker::ordersPath(credentials.m_vendorId);
    for (const QString& status : SAGE_COUPANG_ORDER_STATUSES) {
        QString nextToken;
        QSet<QString> sentNextTokens;
        do {
            sentNextTokens.insert(nextToken);
            const QString query = SageCoupangMallSalesSource::ordersQuery(createdDateRange, status, nextToken);
            const std::function<QNetworkRequest()> buildRequest = [&host, &credentials, &path, &query]() {
                return SageCoupangConnectionChecker::signedRequest(host, credentials, path, query);
            };
            const SageMallHttpReply reply = SageMallHttp::get(buildRequest, SageMall::Coupang, limiter, isCanceled);
            if (reply.m_isCanceled) {
                return false;
            }
            if (!SageMallHttp::isSuccessStatus(reply.m_status)) {
                report.addReply(SAGE_COUPANG_PROBE_LABEL_ORDER_IDS.arg(SAGE_COUPANG_QUERY_STATUS, status,
                                                                       createdDateRange.m_from.toString(Qt::ISODate),
                                                                       createdDateRange.m_to.toString(Qt::ISODate)),
                                reply, QString());
                outOrderIds.m_isComplete = false;
                return true;
            }
            outOrderIds.m_orderIds.unite(SageCoupangApiProbe::orderIds(reply.m_body));
            const QString pageNextToken = SageCoupangApiProbe::nextToken(reply.m_body);
            if (!pageNextToken.isEmpty() && sentNextTokens.contains(pageNextToken)) {
                report.addLine(SAGE_COUPANG_PROBE_LABEL_ORDER_IDS.arg(SAGE_COUPANG_QUERY_STATUS, status,
                                                                      createdDateRange.m_from.toString(Qt::ISODate),
                                                                      createdDateRange.m_to.toString(Qt::ISODate)),
                               SageSalesFormatter::joinedErrorText(SAGE_COUPANG_ERROR_NEXT_TOKEN_REPEATED,
                                                                   SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT.arg(
                                                                       SAGE_COUPANG_KEY_NEXT_TOKEN, pageNextToken)));
                outOrderIds.m_isComplete = false;
                return true;
            }
            nextToken = pageNextToken;
        } while (!nextToken.isEmpty());
    }
    return true;
}

bool probeRocketGrowthRequests(const QString& host, const SageCoupangCredentials& credentials, const QDate& today,
                               SageMallRequestLimiter& rocketGrowthLimiter, const std::function<bool()>& isCanceled,
                               SageMallProbeReport& report, SageCoupangProbeOrderIds& outYesterdayOrderIds)
{
    const QDate yesterday = today.addDays(-SAGE_SALES_ONE_DAY);
    const SageCoupangPaidDateRange yesterdayRange{yesterday, yesterday};
    const SageCoupangPaidDateRange todayRange{today, today};
    QJsonValue firstOrder;
    SageCoupangProbeOrderIds sameDayOrderIds;
    if (!probeRocketGrowthOrders(
            host, credentials, rocketGrowthRequestLabel(yesterday, yesterday, SAGE_COUPANG_PROBE_RG_SHAPE_SAME_DAY),
            [&yesterday](const QString& nextToken) {
                return SageCoupangApiProbe::rocketGrowthOrdersQuery(yesterday, nextToken);
            },
            rocketGrowthLimiter, isCanceled, report, sameDayOrderIds, firstOrder)) {
        return false;
    }
    if (!probeRocketGrowthOrders(
            host, credentials,
            rocketGrowthRequestLabel(yesterday, yesterday.addDays(SAGE_COUPANG_RG_PAID_DATE_TO_EXTRA_DAYS),
                                     SAGE_COUPANG_PROBE_RG_SHAPE_YESTERDAY),
            [&yesterdayRange](const QString& nextToken) {
                return SageCoupangMallSalesSource::rocketGrowthQuery(yesterdayRange, nextToken);
            },
            rocketGrowthLimiter, isCanceled, report, outYesterdayOrderIds, firstOrder)) {
        return false;
    }
    SageCoupangProbeOrderIds todayOrderIds;
    if (!probeRocketGrowthOrders(
            host, credentials,
            rocketGrowthRequestLabel(today, today.addDays(SAGE_COUPANG_RG_PAID_DATE_TO_EXTRA_DAYS),
                                     SAGE_COUPANG_PROBE_RG_SHAPE_TODAY),
            [&todayRange](const QString& nextToken) {
                return SageCoupangMallSalesSource::rocketGrowthQuery(todayRange, nextToken);
            },
            rocketGrowthLimiter, isCanceled, report, todayOrderIds, firstOrder)) {
        return false;
    }
    report.addFieldNames(SAGE_COUPANG_PROBE_LABEL_RG_FIELDS, firstOrder);
    return true;
}

bool probeRocketGrowthOverlap(const QString& host, const SageCoupangCredentials& credentials, const QDate& today,
                              SageMallRequestLimiter& limiter, SageMallRequestLimiter& rocketGrowthLimiter,
                              const std::function<bool()>& isCanceled, SageMallProbeReport& report,
                              SageCoupangProbeOrderIds& outRocketGrowthOrderIds,
                              SageCoupangProbeOrderIds& outOrderSheetOrderIds)
{
    if (!probeRocketGrowthRequests(host, credentials, today, rocketGrowthLimiter, isCanceled, report,
                                   outRocketGrowthOrderIds)) {
        return false;
    }
    const QDate yesterday = today.addDays(-SAGE_SALES_ONE_DAY);
    const SageCoupangCreatedDateRange createdDateRange =
        SageCoupangMallSalesSource::createdDateRanges(yesterday, yesterday).constFirst();
    if (!collectOrderSheetOrderIds(host, credentials, createdDateRange, limiter, isCanceled, report,
                                   outOrderSheetOrderIds)) {
        return false;
    }
    const QString overlap =
        outRocketGrowthOrderIds.m_isComplete && outOrderSheetOrderIds.m_isComplete
            ? SageCoupangApiProbe::overlapSummary(outRocketGrowthOrderIds.m_orderIds, outOrderSheetOrderIds.m_orderIds)
            : SAGE_COUPANG_PROBE_NOT_COMPARABLE;
    report.addLine(SAGE_COUPANG_PROBE_LABEL_RG_OVERLAP.arg(
                       SAGE_COUPANG_RG_QUERY_PAID_DATE_FROM, yesterday.toString(SAGE_COUPANG_RG_DATE_FORMAT),
                       SAGE_COUPANG_RG_QUERY_PAID_DATE_TO,
                       yesterday.addDays(SAGE_COUPANG_RG_PAID_DATE_TO_EXTRA_DAYS).toString(SAGE_COUPANG_RG_DATE_FORMAT),
                       createdDateRange.m_from.toString(Qt::ISODate), createdDateRange.m_to.toString(Qt::ISODate)),
                   overlap);
    return true;
}

std::optional<QSet<QString>> completeOrderIds(const SageCoupangProbeOrderIds& orderIds)
{
    if (!orderIds.m_isComplete) {
        return std::nullopt;
    }
    return orderIds.m_orderIds;
}

struct SageCoupangProbeReturnQuery
{
    QDateTime m_createdAtFrom{};
    QDateTime m_createdAtTo{};
    QString m_filterKey{};
    QString m_filterValue{};
};

QList<SageCoupangProbeReturnQuery> returnQueries(const QDate& today)
{
    const QTimeZone kstZone = kstTimeZone();
    const QDateTime createdAtFrom = today.addDays(-SAGE_COUPANG_PROBE_RETURN_DAYS).startOfDay(kstZone);
    const QDateTime createdAtTo = today.startOfDay(kstZone);
    QList<SageCoupangProbeReturnQuery> queries = {
        {createdAtFrom, createdAtTo, SAGE_COUPANG_QUERY_CANCEL_TYPE, SAGE_COUPANG_CANCEL_TYPE_CANCEL}};
    for (const QString& status : SAGE_COUPANG_RETURN_STATUSES) {
        queries.append({createdAtFrom, createdAtTo, SAGE_COUPANG_QUERY_STATUS, status});
    }
    queries.append({today.addDays(-SAGE_SALES_ONE_DAY).startOfDay(kstZone), createdAtTo, SAGE_COUPANG_QUERY_CANCEL_TYPE,
                    SAGE_COUPANG_CANCEL_TYPE_CANCEL});
    return queries;
}

bool probeReturnRequests(const QString& host, const SageCoupangCredentials& credentials, const QDate& today,
                         const QDate& orderDate, SageMallRequestLimiter& limiter,
                         const std::function<bool()>& isCanceled, SageMallProbeReport& report,
                         const SageCoupangProbeOrderIds& rocketGrowthOrderIds,
                         const SageCoupangProbeOrderIds& orderSheetOrderIds)
{
    const QString path = SageCoupangApiProbe::returnRequestsPath(credentials.m_vendorId);
    const QList<SageCoupangProbeReturnQuery> queries = returnQueries(today);
    for (const SageCoupangProbeReturnQuery& returnQuery : queries) {
        const QString query = SageCoupangApiProbe::returnRequestsQuery(
            returnQuery.m_createdAtFrom, returnQuery.m_createdAtTo, returnQuery.m_filterKey, returnQuery.m_filterValue);
        const std::function<QNetworkRequest()> buildRequest = [&host, &credentials, &path, &query]() {
            return SageCoupangConnectionChecker::signedRequest(host, credentials, path, query);
        };
        const SageMallHttpReply reply = SageMallHttp::get(buildRequest, SageMall::Coupang, limiter, isCanceled);
        if (reply.m_isCanceled) {
            return false;
        }
        const QString filterText =
            SAGE_COUPANG_PROBE_QUERY_FIELD_FORMAT.arg(returnQuery.m_filterKey, returnQuery.m_filterValue);
        const QString createdAtFromText = returnQuery.m_createdAtFrom.toString(SAGE_COUPANG_TIME_FRAME_FORMAT);
        const QString createdAtToText = returnQuery.m_createdAtTo.toString(SAGE_COUPANG_TIME_FRAME_FORMAT);
        const QString label =
            SAGE_COUPANG_PROBE_LABEL_RETURNS.arg(filterText, createdAtFromText, createdAtToText,
                                                 SAGE_COUPANG_QUERY_SEARCH_TYPE, SAGE_COUPANG_SEARCH_TYPE_TIME_FRAME);
        report.addReply(label, reply,
                        SageCoupangApiProbe::returnRequestsSummary(reply.m_body, orderDate,
                                                                   completeOrderIds(rocketGrowthOrderIds),
                                                                   completeOrderIds(orderSheetOrderIds)));
        if (SageMallHttp::isSuccessStatus(reply.m_status)) {
            report.addFieldNames(
                SAGE_COUPANG_PROBE_LABEL_RETURN_FIELDS.arg(filterText, createdAtFromText, createdAtToText),
                SageCoupangApiProbe::firstOrder(reply.m_body));
        }
    }
    return true;
}

}

bool SageCoupangApiProbe::run(const QString& host, const SageCoupangCredentials& credentials, const QDate& today,
                              SageMallRequestLimiter& limiter, SageMallRequestLimiter& rocketGrowthLimiter,
                              const std::function<bool()>& isCanceled, SageMallProbeReport& report)
{
    QJsonValue firstOrderSheet;
    for (const int daysAgo : SAGE_MALL_PROBE_DAYS_AGO) {
        const QDate createdDate = today.addDays(-daysAgo);
        const QString status =
            daysAgo == SAGE_SALES_ONE_DAY ? SAGE_COUPANG_STATUS_ACCEPT : SAGE_COUPANG_STATUS_FINAL_DELIVERY;
        const QString label =
            SAGE_MALL_PROBE_DAY_LABEL_FORMAT.arg(ordersLabel(status, SAGE_COUPANG_SINGLE_ROW_PAGE_SIZE),
                                                 QString::number(daysAgo), createdDate.toString(Qt::ISODate));
        if (!probeOrderSheets(host, credentials, createdDate, status, SAGE_COUPANG_SINGLE_ROW_PAGE_SIZE, label, limiter,
                              isCanceled, report, firstOrderSheet)) {
            return false;
        }
    }

    const QDate yesterday = today.addDays(-SAGE_SALES_ONE_DAY);
    const QString largePageLabel = SAGE_MALL_PROBE_DAY_LABEL_FORMAT.arg(
        ordersLabel(SAGE_COUPANG_STATUS_ACCEPT, SAGE_COUPANG_PROBE_LARGE_PAGE_SIZE),
        QString::number(SAGE_SALES_ONE_DAY), yesterday.toString(Qt::ISODate));
    if (!probeOrderSheets(host, credentials, yesterday, SAGE_COUPANG_STATUS_ACCEPT, SAGE_COUPANG_PROBE_LARGE_PAGE_SIZE,
                          largePageLabel, limiter, isCanceled, report, firstOrderSheet)) {
        return false;
    }
    report.addFieldNames(SAGE_COUPANG_PROBE_LABEL_FIELDS, firstOrderSheet);

    SageCoupangProbeOrderIds rocketGrowthOrderIds;
    SageCoupangProbeOrderIds orderSheetOrderIds;
    if (!probeRocketGrowthOverlap(host, credentials, today, limiter, rocketGrowthLimiter, isCanceled, report,
                                  rocketGrowthOrderIds, orderSheetOrderIds)) {
        return false;
    }
    return probeReturnRequests(host, credentials, today, yesterday, limiter, isCanceled, report, rocketGrowthOrderIds,
                               orderSheetOrderIds);
}

QString SageCoupangApiProbe::ordersQuery(const QDate& createdDate, const QString& status, int maxPerPage)
{
    const QTimeZone kstZone = kstTimeZone();
    const QString day = createdDate.startOfDay(kstZone).toString(SAGE_COUPANG_CREATED_AT_DATE_FORMAT);
    const QString pageSize = QString::number(maxPerPage);
    return QString::fromLatin1(SageMallHttp::formBody({{SAGE_COUPANG_QUERY_CREATED_AT_FROM, day},
                                                       {SAGE_COUPANG_QUERY_CREATED_AT_TO, day},
                                                       {SAGE_COUPANG_QUERY_STATUS, status},
                                                       {SAGE_COUPANG_QUERY_MAX_PER_PAGE, pageSize}}));
}

QString SageCoupangApiProbe::rocketGrowthOrdersQuery(const QDate& paidDate, const QString& nextToken)
{
    const QString day = paidDate.toString(SAGE_COUPANG_RG_DATE_FORMAT);
    QList<std::pair<QString, QString>> fields = {{SAGE_COUPANG_RG_QUERY_PAID_DATE_FROM, day},
                                                 {SAGE_COUPANG_RG_QUERY_PAID_DATE_TO, day}};
    if (!nextToken.isEmpty()) {
        fields.append(std::make_pair(SAGE_COUPANG_QUERY_NEXT_TOKEN, nextToken));
    }
    return QString::fromLatin1(SageMallHttp::formBody(fields));
}

SageCoupangProbePage SageCoupangApiProbe::readPage(const QByteArray& body, const QDate& createdDate)
{
    const QJsonObject root = QJsonDocument::fromJson(body).object();
    const QJsonArray orderSheets = root.value(SAGE_COUPANG_KEY_DATA).toArray();
    SageCoupangProbePage page;
    page.m_count = static_cast<int>(orderSheets.size());
    page.m_hasNextToken = !root.value(SAGE_COUPANG_KEY_NEXT_TOKEN).toString().isEmpty();
    for (const QJsonValue& orderSheet : orderSheets) {
        const QJsonObject orderSheetObject = orderSheet.toObject();
        if (isInKstDay(orderSheetObject.value(SAGE_COUPANG_KEY_ORDERED_AT).toString(), createdDate)) {
            ++page.m_orderedAtInWindowCount;
        }
        if (isInKstDay(orderSheetObject.value(SAGE_COUPANG_KEY_PAID_AT).toString(), createdDate)) {
            ++page.m_paidAtInWindowCount;
        }
    }
    if (!orderSheets.isEmpty()) {
        page.m_firstOrderSheet = orderSheets.first();
    }
    return page;
}

QString SageCoupangApiProbe::rocketGrowthSummary(const QByteArray& body)
{
    const QJsonObject root = QJsonDocument::fromJson(body).object();
    const QJsonValue orders = root.value(SAGE_COUPANG_KEY_DATA);
    if (orders.isArray()) {
        const QJsonArray orderArray = orders.toArray();
        return zeroLinesText(
            SAGE_COUPANG_PROBE_RG_SUMMARY_FORMAT.arg(QString::number(orderArray.size()), SAGE_COUPANG_KEY_PAID_AT,
                                                     paidDateCountsText(orderArray), SAGE_COUPANG_KEY_ORDER_ID,
                                                     SAGE_COUPANG_KEY_VENDOR_ITEM_ID,
                                                     QString::number(repeatedOrderItemKeyCount(orderArray))),
            orderArray);
    }
    const QStringList keys = root.keys();
    return SAGE_COUPANG_PROBE_RG_NO_DATA_FORMAT.arg(
        SAGE_COUPANG_KEY_DATA, keys.isEmpty() ? SAGE_MALL_PROBE_NONE : keys.join(SAGE_MALL_PROBE_LIST_SEPARATOR));
}

QSet<QString> SageCoupangApiProbe::orderIds(const QByteArray& body)
{
    QSet<QString> ids;
    const QJsonArray orders = QJsonDocument::fromJson(body).object().value(SAGE_COUPANG_KEY_DATA).toArray();
    for (const QJsonValue& order : orders) {
        const QString orderId = order.toObject().value(SAGE_COUPANG_KEY_ORDER_ID).toVariant().toString();
        if (!orderId.isEmpty()) {
            ids.insert(orderId);
        }
    }
    return ids;
}

QJsonValue SageCoupangApiProbe::firstOrder(const QByteArray& body)
{
    const QJsonArray orders = QJsonDocument::fromJson(body).object().value(SAGE_COUPANG_KEY_DATA).toArray();
    return orders.isEmpty() ? QJsonValue() : orders.first();
}

QString SageCoupangApiProbe::nextToken(const QByteArray& body)
{
    return QJsonDocument::fromJson(body).object().value(SAGE_COUPANG_KEY_NEXT_TOKEN).toVariant().toString();
}

QString SageCoupangApiProbe::overlapSummary(const QSet<QString>& rocketGrowthOrderIds,
                                            const QSet<QString>& orderSheetOrderIds)
{
    const qsizetype overlapCount = QSet<QString>(rocketGrowthOrderIds).intersect(orderSheetOrderIds).size();
    return SAGE_COUPANG_PROBE_OVERLAP_FORMAT.arg(rocketGrowthOrderIds.size())
        .arg(orderSheetOrderIds.size())
        .arg(overlapCount);
}

QString SageCoupangApiProbe::returnRequestsPath(const QString& vendorId)
{
    return SAGE_COUPANG_RETURN_REQUESTS_PATH.arg(vendorId);
}

QString SageCoupangApiProbe::returnRequestsQuery(const QDateTime& createdAtFrom, const QDateTime& createdAtTo,
                                                 const QString& filterKey, const QString& filterValue)
{
    const QTimeZone kstZone = kstTimeZone();
    return QString::fromLatin1(SageMallHttp::formBody(
        {{SAGE_COUPANG_QUERY_SEARCH_TYPE, SAGE_COUPANG_SEARCH_TYPE_TIME_FRAME},
         {SAGE_COUPANG_QUERY_CREATED_AT_FROM,
          createdAtFrom.toTimeZone(kstZone).toString(SAGE_COUPANG_TIME_FRAME_FORMAT)},
         {SAGE_COUPANG_QUERY_CREATED_AT_TO, createdAtTo.toTimeZone(kstZone).toString(SAGE_COUPANG_TIME_FRAME_FORMAT)},
         {filterKey, filterValue}}));
}

QString SageCoupangApiProbe::returnRequestsSummary(const QByteArray& body, const QDate& orderDate,
                                                   const std::optional<QSet<QString>>& rocketGrowthOrderIds,
                                                   const std::optional<QSet<QString>>& orderSheetOrderIds)
{
    const QJsonArray requests = QJsonDocument::fromJson(body).object().value(SAGE_COUPANG_KEY_DATA).toArray();
    const QSet<QString> returnOrderIds = orderIds(body);
    const SageCoupangCreatedDateRange orderSheetRange =
        SageCoupangMallSalesSource::createdDateRanges(orderDate, orderDate).constFirst();
    const std::function<QString(const std::optional<QSet<QString>>&)> overlapText =
        [&returnOrderIds](const std::optional<QSet<QString>>& otherOrderIds) {
            if (!otherOrderIds.has_value()) {
                return SAGE_COUPANG_PROBE_NOT_COMPARABLE;
            }
            return QString::number(QSet<QString>(returnOrderIds).intersect(*otherOrderIds).size());
        };
    return SAGE_COUPANG_PROBE_RETURN_SUMMARY_FORMAT.arg(
        QString::number(requests.size()), SAGE_COUPANG_RG_QUERY_PAID_DATE_FROM,
        orderDate.toString(SAGE_COUPANG_RG_DATE_FORMAT), SAGE_COUPANG_RG_QUERY_PAID_DATE_TO,
        orderDate.addDays(SAGE_COUPANG_RG_PAID_DATE_TO_EXTRA_DAYS).toString(SAGE_COUPANG_RG_DATE_FORMAT),
        overlapText(rocketGrowthOrderIds), orderSheetRange.m_from.toString(Qt::ISODate),
        orderSheetRange.m_to.toString(Qt::ISODate), overlapText(orderSheetOrderIds));
}

bool SageCoupangApiProbe::isInKstDay(const QString& dateTimeText, const QDate& day)
{
    const QTimeZone kstZone = kstTimeZone();
    QDateTime moment = QDateTime::fromString(dateTimeText, Qt::ISODateWithMs);
    if (!moment.isValid()) {
        return false;
    }
    if (moment.timeRepresentation().timeSpec() == Qt::LocalTime) {
        moment = QDateTime(moment.date(), moment.time(), kstZone);
    }
    const QDateTime dayStart = day.startOfDay(kstZone);
    return moment >= dayStart && moment < dayStart.addDays(SAGE_SALES_ONE_DAY);
}
