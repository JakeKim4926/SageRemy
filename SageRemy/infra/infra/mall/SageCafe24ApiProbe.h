#pragma once

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QJsonValue>
#include <QString>
#include <QUrl>

#include <functional>
#include <optional>

class SageMallProbeReport;
class SageMallRequestLimiter;
struct SageMallHttpReply;

struct SageCafe24ProbeTimeRange
{
    QDateTime m_start{};
    QDateTime m_end{};
};

class SageCafe24ApiProbe
{
public:
    static bool
    run(const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>&
            buildApiUrl,
        const std::function<QUrl(const QString& path)>& buildAnalyticsApiUrl, const QString& mallId,
        const QString& accessToken, const QByteArray& tokenBody, const QDate& today, SageMallRequestLimiter& limiter,
        const std::function<bool()>& isCanceled, SageMallProbeReport& report);
    static SageCafe24ProbeTimeRange halfDayRange(const QDate& day);
    static QString ordersCountQuery(const QString& startDate, const QString& endDate);
    static QString ordersQuery(const QDate& startDate, const QDate& endDate);
    static std::optional<int> orderCount(const QByteArray& body);
    static QJsonValue firstOrder(const QByteArray& body);
    static QString countComparison(const std::optional<int>& dayCount, const std::optional<int>& halfDayCount);
    static QString countListComparison(const std::optional<int>& count, const QByteArray& listBody);
    static QString visitorsQuery(const QString& mallId, const QDate& day);
    static void addVisitorsReply(const QString& label, const SageMallHttpReply& reply, SageMallProbeReport& report);
    static void addVisitorsItems(const QByteArray& body, SageMallProbeReport& report);
    static QString orderAmountsSummary(const QByteArray& body);
    static QString unknownOrderPlaceIds(const QByteArray& body);
    static QString discountedItemsSummary(const QByteArray& body);
    static QString beforePaymentItemsSummary(const QByteArray& body);
};
