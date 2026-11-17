#include "infra/mall/SageCoupangApiProbe.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageCoupangConnectionChecker.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QStringList>
#include <QTimeZone>

#include <functional>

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

bool probeRocketGrowthOrders(const QString& host, const SageCoupangCredentials& credentials, const QDate& paidDate,
                             SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled,
                             SageMallProbeReport& report)
{
    const QString path = SageCoupangApiProbe::rocketGrowthOrdersPath(credentials.m_vendorId);
    const QString query = SageCoupangApiProbe::rocketGrowthOrdersQuery(paidDate);
    const std::function<QNetworkRequest()> buildRequest = [&host, &credentials, &path, &query]() {
        return SageCoupangConnectionChecker::signedRequest(host, credentials, path, query);
    };
    const SageMallHttpReply reply = SageMallHttp::get(buildRequest, SageMall::Coupang, limiter, isCanceled);
    if (reply.m_isCanceled) {
        return false;
    }
    const QString rocketGrowthLabel =
        SAGE_COUPANG_PROBE_LABEL_RG.arg(SAGE_COUPANG_RG_QUERY_PAID_DATE_FROM, SAGE_COUPANG_RG_QUERY_PAID_DATE_TO);
    const QString label = SAGE_MALL_PROBE_DAY_LABEL_FORMAT.arg(rocketGrowthLabel, QString::number(SAGE_SALES_ONE_DAY),
                                                               paidDate.toString(Qt::ISODate));
    report.addReply(label, reply, SageCoupangApiProbe::rocketGrowthSummary(reply.m_body));
    return true;
}

}

bool SageCoupangApiProbe::run(const QString& host, const SageCoupangCredentials& credentials, const QDate& today,
                              SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled,
                              SageMallProbeReport& report)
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

    return probeRocketGrowthOrders(host, credentials, yesterday, limiter, isCanceled, report);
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

QString SageCoupangApiProbe::rocketGrowthOrdersPath(const QString& vendorId)
{
    return SAGE_COUPANG_RG_ORDERS_PATH.arg(vendorId);
}

QString SageCoupangApiProbe::rocketGrowthOrdersQuery(const QDate& paidDate)
{
    const QString day = paidDate.toString(SAGE_COUPANG_RG_DATE_FORMAT);
    return QString::fromLatin1(SageMallHttp::formBody(
        {{SAGE_COUPANG_RG_QUERY_PAID_DATE_FROM, day}, {SAGE_COUPANG_RG_QUERY_PAID_DATE_TO, day}}));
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
        return SAGE_MALL_PROBE_COUNT_FORMAT.arg(orders.toArray().size());
    }
    const QStringList keys = root.keys();
    return SAGE_COUPANG_PROBE_RG_NO_DATA_FORMAT.arg(
        SAGE_COUPANG_KEY_DATA, keys.isEmpty() ? SAGE_MALL_PROBE_NONE : keys.join(SAGE_MALL_PROBE_LIST_SEPARATOR));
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
