#pragma once

#include "core/dashboard/SageMallFetchErrorDto.h"
#include "infra/mall/ISageMallHourlySalesSource.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QSet>
#include <QString>

#include <functional>

class SageMallDataCheckLog;
class SageMallRequestLimiter;
class SageMallSettingsRepository;
struct SageCoupangCredentials;
struct SageMallDataCheckNoteDto;
struct SageMallHttpReply;

struct SageCoupangCreatedDateRange
{
    QDate m_from{};
    QDate m_to{};
};

struct SageCoupangPaidDateRange
{
    QDate m_from{};
    QDate m_to{};
};

class SageCoupangMallSalesSource : public ISageMallHourlySalesSource
{
public:
    SageCoupangMallSalesSource(const QString& host, SageMallRequestLimiter& requestLimiter,
                               SageMallRequestLimiter& rocketGrowthRequestLimiter,
                               const SageMallSettingsRepository& settingsRepository,
                               const SageMallDataCheckLog& dataCheckLog);

    bool canProvideVisitors() const override;
    bool canDeductAllRefunds() const override;
    bool fetchHourlySales(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                          QList<SageSalesDayDto>& outDays, SageMallFetchErrorDto& outError) const override;

    static QString ordersQuery(const SageCoupangCreatedDateRange& createdDateRange, const QString& status,
                               const QString& nextToken);
    static QList<SageCoupangCreatedDateRange> createdDateRanges(const QDate& firstPaidDate, const QDate& lastPaidDate);
    static bool addOrderSheets(const QByteArray& body, const QDateTime& until, QSet<QString>& seenShipmentBoxIds,
                               QList<SageSalesDayDto>& days, QString& outNextToken,
                               QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError);
    static QString rocketGrowthQuery(const SageCoupangPaidDateRange& paidDateRange, const QString& nextToken);
    static QList<SageCoupangPaidDateRange> paidDateRanges(const QDate& firstPaidDate, const QDate& lastPaidDate);
    static bool addRocketGrowthOrders(const QByteArray& body, const QDateTime& until, QSet<QString>& seenOrderItemKeys,
                                      QList<SageSalesDayDto>& days, QString& outNextToken,
                                      QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError);
    static bool readNextToken(const QJsonObject& response, QString& outNextToken, SageMallFetchErrorDto& outError);

private:
    bool fetchDays(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                   QList<SageSalesDayDto>& outDays, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                   SageMallFetchErrorDto& outError) const;
    bool readCredentials(SageCoupangCredentials& outCredentials, SageMallFetchErrorDto& outError) const;
    SageMallHttpReply requestOrdersPage(const SageCoupangCredentials& credentials, const QString& query,
                                        const std::function<bool()>& isCanceled) const;
    bool fetchStatusPages(const SageCoupangCredentials& credentials,
                          const SageCoupangCreatedDateRange& createdDateRange, const QString& status,
                          const QDateTime& until, const std::function<bool()>& isCanceled,
                          QSet<QString>& seenShipmentBoxIds, QList<SageSalesDayDto>& days,
                          QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError) const;
    SageMallHttpReply requestRocketGrowthPage(const SageCoupangCredentials& credentials, const QString& query,
                                              const std::function<bool()>& isCanceled) const;
    bool fetchRocketGrowthPages(const SageCoupangCredentials& credentials,
                                const SageCoupangPaidDateRange& paidDateRange, const QDateTime& until,
                                const std::function<bool()>& isCanceled, QSet<QString>& seenOrderItemKeys,
                                QList<SageSalesDayDto>& days, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                                SageMallFetchErrorDto& outError) const;

private:
    QString m_host{};
    SageMallRequestLimiter& m_requestLimiter;
    SageMallRequestLimiter& m_rocketGrowthRequestLimiter;
    const SageMallSettingsRepository& m_settingsRepository;
    const SageMallDataCheckLog& m_dataCheckLog;
};
