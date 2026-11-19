#include "infra/mall/SageNaverApiProbe.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"
#include "infra/mall/SageMallHttp.h"
#include "infra/mall/SageMallProbeReport.h"
#include "infra/mall/SageMallRequestLimiter.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QTimeZone>
#include <QUrl>

#include <functional>

namespace {

bool probeOrders(const QString& host, const QString& accessToken, const QDate& payDate, int pageSize,
                 const QString& label, SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled,
                 SageMallProbeReport& report, QJsonValue& outFirstProductOrder)
{
    const QString query = SageNaverApiProbe::ordersQuery(payDate, pageSize);
    const SageMallHttpReply reply = SageMallHttp::get(
        [&host, &query, &accessToken]() {
            QNetworkRequest request(QUrl(host + SAGE_NAVER_ORDERS_PATH + SAGE_HTTP_QUERY_MARK + query));
            request.setRawHeader(SAGE_HTTP_HEADER_AUTHORIZATION, SAGE_MALL_BEARER_FORMAT.arg(accessToken).toUtf8());
            return request;
        },
        SageMall::Naver, limiter, isCanceled);
    if (reply.m_isCanceled) {
        return false;
    }
    const SageNaverProbePage page = SageNaverApiProbe::readPage(reply.m_body);
    report.addReply(label, reply,
                    SAGE_NAVER_PROBE_PAGE_FORMAT.arg(QString::number(page.m_count), SAGE_NAVER_KEY_HAS_NEXT,
                                                     SageMallProbeReport::flagText(page.m_hasNext)));
    if (SageMallHttp::isSuccessStatus(reply.m_status) && !outFirstProductOrder.isObject() &&
        page.m_firstProductOrder.isObject()) {
        outFirstProductOrder = page.m_firstProductOrder;
    }
    return true;
}

QString ordersLabel(int pageSize)
{
    return SAGE_NAVER_PROBE_LABEL_ORDERS.arg(SAGE_NAVER_QUERY_PAGE_SIZE, QString::number(pageSize));
}

QString dayLabel(const QString& label, int daysAgo, const QDate& day)
{
    return SAGE_MALL_PROBE_DAY_LABEL_FORMAT.arg(label, QString::number(daysAgo), day.toString(Qt::ISODate));
}

}

bool SageNaverApiProbe::run(const QString& host, const QString& accessToken, const QByteArray& tokenBody,
                            const QDate& today, SageMallRequestLimiter& limiter,
                            const std::function<bool()>& isCanceled, SageMallProbeReport& report)
{
    const QJsonObject token = QJsonDocument::fromJson(tokenBody).object();
    report.addLine(SAGE_MALL_PROBE_TOKEN_LABEL_FORMAT.arg(SAGE_NAVER_KEY_EXPIRES_IN),
                   SageMallProbeReport::valueText(token.value(SAGE_NAVER_KEY_EXPIRES_IN)));

    QJsonValue firstProductOrder;
    const QString smallPageLabel = ordersLabel(SAGE_NAVER_SINGLE_ROW_PAGE_SIZE);
    for (const int daysAgo : SAGE_MALL_PROBE_DAYS_AGO) {
        const QDate payDate = today.addDays(-daysAgo);
        if (!probeOrders(host, accessToken, payDate, SAGE_NAVER_SINGLE_ROW_PAGE_SIZE,
                         dayLabel(smallPageLabel, daysAgo, payDate), limiter, isCanceled, report, firstProductOrder)) {
            return false;
        }
    }
    const QDate yesterday = today.addDays(-SAGE_SALES_ONE_DAY);
    for (const int pageSize : SAGE_NAVER_PROBE_LARGE_PAGE_SIZES) {
        const QString label = dayLabel(ordersLabel(pageSize), SAGE_SALES_ONE_DAY, yesterday);
        if (!probeOrders(host, accessToken, yesterday, pageSize, label, limiter, isCanceled, report,
                         firstProductOrder)) {
            return false;
        }
    }
    report.addFieldNames(SAGE_NAVER_PROBE_LABEL_FIELDS, firstProductOrder);
    return true;
}

QString SageNaverApiProbe::ordersQuery(const QDate& payDate, int pageSize)
{
    const QTimeZone kstZone = kstTimeZone();
    const QString from = payDate.startOfDay(kstZone).toString(Qt::ISODateWithMs);
    const QString to = payDate.endOfDay(kstZone).toString(Qt::ISODateWithMs);
    return QString::fromLatin1(SageMallHttp::formBody({{SAGE_NAVER_QUERY_FROM, from},
                                                       {SAGE_NAVER_QUERY_TO, to},
                                                       {SAGE_NAVER_QUERY_RANGE_TYPE, SAGE_NAVER_RANGE_TYPE_PAYED},
                                                       {SAGE_NAVER_QUERY_PAGE_SIZE, QString::number(pageSize)}}));
}

SageNaverProbePage SageNaverApiProbe::readPage(const QByteArray& body)
{
    const QJsonObject data = QJsonDocument::fromJson(body).object().value(SAGE_NAVER_KEY_DATA).toObject();
    const QJsonArray contents = data.value(SAGE_NAVER_KEY_CONTENTS).toArray();
    SageNaverProbePage page;
    page.m_count = static_cast<int>(contents.size());
    page.m_hasNext = data.value(SAGE_NAVER_KEY_PAGINATION).toObject().value(SAGE_NAVER_KEY_HAS_NEXT).toBool();
    if (!contents.isEmpty()) {
        page.m_firstProductOrder = contents.first();
    }
    return page;
}
