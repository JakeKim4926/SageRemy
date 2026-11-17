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

class ISageMallSettingsRepository;
class SageCafe24AccessTokenSource;
class SageMallRequestLimiter;
struct SageCafe24AccessToken;
struct SageCafe24OrderPlaces;
struct SageMallHttpReply;

struct SageCafe24PaymentDateRange
{
    QDate m_from{};
    QDate m_to{};
};

class SageCafe24MallSalesSource : public ISageMallHourlySalesSource
{
public:
    SageCafe24MallSalesSource(
        const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)>&
            buildApiUrl,
        const std::function<QUrl(const QString& path)>& buildAnalyticsApiUrl, SageMallRequestLimiter& requestLimiter,
        const SageCafe24AccessTokenSource& accessTokenSource, const ISageMallSettingsRepository& settingsRepository);

    bool canProvideVisitors() const override;
    bool canDeductAllRefunds() const override;
    bool fetchHourlySales(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                          QList<SageSalesDayDto>& outDays, SageMallErrorKind& outErrorKind,
                          QString& outError) const override;

    static QUrl analyticsApiUrl(const QString& path);
    static QString ordersQuery(const SageCafe24PaymentDateRange& paymentDateRange, int offset);
    static QString visitorsQuery(const QString& mallId, const QDate& date);
    static QList<SageCafe24PaymentDateRange> paymentDateRanges(const QDate& firstDate, const QDate& lastDate);
    static bool addOrders(const QByteArray& body, const QDateTime& until, const SageCafe24OrderPlaces& orderPlaces,
                          QSet<QString>& seenOrderIds, QList<SageSalesDayDto>& days, qsizetype& outOrderCount,
                          QString& outError);
    static bool addVisitors(const QByteArray& body, const QDate& date, QList<SageSalesDayDto>& days, QString& outError);

private:
    bool sendRequest(const std::function<bool(const QString& mallId, QUrl& outUrl, QString& outError)>& buildUrl,
                     const SageCafe24AccessToken& accessToken, const std::function<bool()>& isCanceled,
                     SageMallHttpReply& outReply, QString& outError) const;
    bool requestPage(const std::function<bool(const QString& mallId, QUrl& outUrl, QString& outError)>& buildUrl,
                     const std::function<bool()>& isCanceled, SageCafe24AccessToken& accessToken,
                     SageMallHttpReply& outReply, QString& outError) const;
    bool fetchRangePages(const SageCafe24PaymentDateRange& paymentDateRange, const QDateTime& until,
                         const SageCafe24OrderPlaces& orderPlaces, const std::function<bool()>& isCanceled,
                         SageCafe24AccessToken& accessToken, QSet<QString>& seenOrderIds, QList<SageSalesDayDto>& days,
                         QString& outError) const;
    bool fetchVisitors(const QList<SageCafe24PaymentDateRange>& dateRanges, const std::function<bool()>& isCanceled,
                       SageCafe24AccessToken& accessToken, QList<SageSalesDayDto>& days, QString& outError) const;
    bool fetchVisitorDay(const QDate& date, const std::function<bool()>& isCanceled, SageCafe24AccessToken& accessToken,
                         QList<SageSalesDayDto>& days, bool& outIsForbidden, QString& outError) const;

private:
    std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)> m_buildApiUrl{};
    std::function<QUrl(const QString& path)> m_buildAnalyticsApiUrl{};
    SageMallRequestLimiter& m_requestLimiter;
    const SageCafe24AccessTokenSource& m_accessTokenSource;
    const ISageMallSettingsRepository& m_settingsRepository;
};
