#include "infra/mall/SageCafe24ApiProbe.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageCafe24ConnectionChecker.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QTime>
#include <QTimeZone>
#include <QUrl>

#include <functional>

namespace {

SageMallHttpReply sendProbeRequest(const QString& mallId, const QString& accessToken, const QString& path,
                                   const QString& query, SageMallRequestLimiter& limiter,
                                   const std::function<bool()>& isCanceled, QString& outError)
{
    QUrl url;
    if (!SageCafe24ConnectionChecker::apiUrl(mallId, path, url, outError)) {
        return {};
    }
    url.setQuery(query);
    QNetworkRequest request(url);
    request.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION, SAGE_MALL_BEARER_FORMAT.arg(accessToken).toUtf8());
    request.setRawHeader(SAGE_HTTP_HEADER_CONTENT_TYPE, SAGE_HTTP_JSON_CONTENT_TYPE);
    return SageMallHttp::get([&request]() { return request; }, SageMall::Cafe24, limiter, isCanceled);
}

bool probeOrderCount(const QString& mallId, const QString& accessToken, const QString& startDate,
                     const QString& endDate, const QString& label, SageMallRequestLimiter& limiter,
                     const std::function<bool()>& isCanceled, SageMallProbeReport& report, std::optional<int>& outCount)
{
    QString error;
    const SageMallHttpReply reply =
        sendProbeRequest(mallId, accessToken, SAGE_CAFE24_ORDERS_COUNT_PATH,
                         SageCafe24ApiProbe::ordersCountQuery(startDate, endDate), limiter, isCanceled, error);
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
    if (SageMallProbeReport::isSuccess(reply.m_status)) {
        outCount = count;
    }
    return true;
}

bool probeOrderFields(const QString& mallId, const QString& accessToken, const QDate& today,
                      SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled,
                      SageMallProbeReport& report)
{
    const QDate startDate = today.addDays(-SAGE_CAFE24_PROBE_ORDERS_DAYS_AGO);
    const QDate endDate = today.addDays(-SAGE_SALES_ONE_DAY);
    const QString label = SAGE_CAFE24_PROBE_LABEL_ORDERS.arg(
        QString::number(SAGE_CAFE24_PROBE_ORDERS_DAYS_AGO), SAGE_CAFE24_QUERY_LIMIT,
        QString::number(SAGE_CAFE24_PROBE_ORDERS_LIMIT), SAGE_CAFE24_QUERY_EMBED, SAGE_CAFE24_EMBED_ITEMS);
    QString error;
    const SageMallHttpReply reply =
        sendProbeRequest(mallId, accessToken, SAGE_CAFE24_ORDERS_PATH,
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

}

bool SageCafe24ApiProbe::run(const QString& mallId, const QString& accessToken, const QByteArray& tokenBody,
                             const QDate& today, SageMallRequestLimiter& limiter,
                             const std::function<bool()>& isCanceled, SageMallProbeReport& report)
{
    const QJsonObject token = QJsonDocument::fromJson(tokenBody).object();
    for (const QString& key : SAGE_CAFE24_PROBE_TOKEN_KEYS) {
        report.addLine(SAGE_MALL_PROBE_TOKEN_LABEL_FORMAT.arg(key), SageMallProbeReport::valueText(token.value(key)));
    }

    std::optional<int> yesterdayCount;
    for (const int daysAgo : SAGE_MALL_PROBE_DAYS_AGO) {
        const QString day = today.addDays(-daysAgo).toString(Qt::ISODate);
        const QString label =
            SAGE_MALL_PROBE_DAY_LABEL_FORMAT.arg(SAGE_CAFE24_PROBE_LABEL_COUNT, QString::number(daysAgo), day);
        std::optional<int> count;
        if (!probeOrderCount(mallId, accessToken, day, day, label, limiter, isCanceled, report, count)) {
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
    if (!probeOrderCount(mallId, accessToken, halfDay.m_start.toString(Qt::ISODate),
                         halfDay.m_end.toString(Qt::ISODate), halfDayLabel, limiter, isCanceled, report,
                         halfDayCount)) {
        return false;
    }
    report.addLine(SAGE_CAFE24_PROBE_LABEL_HALF_DAY_COMPARE.arg(SAGE_CAFE24_KEY_COUNT),
                   countComparison(yesterdayCount, halfDayCount));

    return probeOrderFields(mallId, accessToken, today, limiter, isCanceled, report);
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
