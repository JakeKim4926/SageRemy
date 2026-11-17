#pragma once

#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QJsonValue>
#include <QSet>
#include <QString>

#include <functional>
#include <optional>

class SageMallProbeReport;
class SageMallRequestLimiter;
struct SageCoupangCredentials;

struct SageCoupangProbePage
{
    int m_count = SAGE_MALL_PROBE_COUNT_NONE;
    bool m_hasNextToken = false;
    int m_orderedAtInWindowCount = SAGE_MALL_PROBE_COUNT_NONE;
    int m_paidAtInWindowCount = SAGE_MALL_PROBE_COUNT_NONE;
    QJsonValue m_firstOrderSheet{};
};

class SageCoupangApiProbe
{
public:
    static bool run(const QString& host, const SageCoupangCredentials& credentials, const QDate& today,
                    SageMallRequestLimiter& limiter, SageMallRequestLimiter& rocketGrowthLimiter,
                    const std::function<bool()>& isCanceled, SageMallProbeReport& report);
    static QString ordersQuery(const QDate& createdDate, const QString& status, int maxPerPage);
    static QString rocketGrowthOrdersQuery(const QDate& paidDate, const QString& nextToken);
    static SageCoupangProbePage readPage(const QByteArray& body, const QDate& createdDate);
    static QString rocketGrowthSummary(const QByteArray& body);
    static QSet<QString> orderIds(const QByteArray& body);
    static QJsonValue firstOrder(const QByteArray& body);
    static QString nextToken(const QByteArray& body);
    static QString overlapSummary(const QSet<QString>& rocketGrowthOrderIds, const QSet<QString>& orderSheetOrderIds);
    static QString returnRequestsPath(const QString& vendorId);
    static QString returnRequestsQuery(const QDateTime& createdAtFrom, const QDateTime& createdAtTo,
                                       const QString& filterKey, const QString& filterValue);
    static QString returnRequestsSummary(const QByteArray& body, const QDate& orderDate,
                                         const std::optional<QSet<QString>>& rocketGrowthOrderIds,
                                         const std::optional<QSet<QString>>& orderSheetOrderIds);
    static bool isInKstDay(const QString& dateTimeText, const QDate& day);
};
