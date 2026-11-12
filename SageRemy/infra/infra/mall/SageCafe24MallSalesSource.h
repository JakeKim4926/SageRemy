#pragma once

#include "infra/mall/ISageMallHourlySalesSource.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QList>
#include <QSet>
#include <QString>
#include <QUrl>

#include <functional>

class SageCafe24AccessTokenSource;
class SageMallRequestLimiter;
struct SageCafe24AccessToken;
struct SageMallHttpReply;

struct SageCafe24PaymentDateRange
{
    QDate m_from{};
    QDate m_to{};
};

class SageCafe24MallSalesSource : public ISageMallHourlySalesSource
{
public:
    SageCafe24MallSalesSource(const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl,
                                                       QString& outError)>& buildApiUrl,
                              SageMallRequestLimiter& requestLimiter,
                              const SageCafe24AccessTokenSource& accessTokenSource);

    bool fetchHourlySales(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                          QList<SageSalesDayDto>& outDays, QString& outError) const override;

    static QString ordersQuery(const SageCafe24PaymentDateRange& paymentDateRange, int offset);
    static QList<SageCafe24PaymentDateRange> paymentDateRanges(const QDate& firstDate, const QDate& lastDate);
    static bool addOrders(const QByteArray& body, const QDateTime& until, QSet<QString>& seenOrderIds,
                          QList<SageSalesDayDto>& days, qsizetype& outOrderCount, QString& outError);

private:
    bool sendOrdersRequest(const SageCafe24AccessToken& accessToken, const QString& query,
                           const std::function<bool()>& isCanceled, SageMallHttpReply& outReply,
                           QString& outError) const;
    bool requestOrdersPage(const QString& query, const std::function<bool()>& isCanceled,
                           SageCafe24AccessToken& accessToken, SageMallHttpReply& outReply, QString& outError) const;
    bool fetchRangePages(const SageCafe24PaymentDateRange& paymentDateRange, const QDateTime& until,
                         const std::function<bool()>& isCanceled, SageCafe24AccessToken& accessToken,
                         QSet<QString>& seenOrderIds, QList<SageSalesDayDto>& days, QString& outError) const;

private:
    std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)> m_buildApiUrl{};
    SageMallRequestLimiter& m_requestLimiter;
    const SageCafe24AccessTokenSource& m_accessTokenSource;
};
