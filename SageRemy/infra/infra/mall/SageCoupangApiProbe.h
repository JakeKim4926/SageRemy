#pragma once

#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QDate>
#include <QJsonValue>
#include <QString>

#include <functional>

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
                    SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled,
                    SageMallProbeReport& report);
    static QString ordersQuery(const QDate& createdDate, const QString& status, int maxPerPage);
    static QString rocketGrowthOrdersPath(const QString& vendorId);
    static QString rocketGrowthOrdersQuery(const QDate& paidDate);
    static SageCoupangProbePage readPage(const QByteArray& body, const QDate& createdDate);
    static QString rocketGrowthSummary(const QByteArray& body);
    static bool isInKstDay(const QString& dateTimeText, const QDate& day);
};
