#pragma once

#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesRequest.h"
#include "infra/mall/ISageMallHourlySalesSource.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QList>
#include <QSet>
#include <QString>

#include <functional>

class SageMallRequestLimiter;
class SageMallSettingsRepository;
class SageSalesPeriodRange;

class SageNaverMallSalesSource : public ISageMallHourlySalesSource
{
public:
    SageNaverMallSalesSource(const QString& host, SageMallRequestLimiter& requestLimiter,
                             const SageMallSettingsRepository& settingsRepository,
                             const std::function<QDateTime()>& currentDateTime);

    bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, QString& outError) const override;
    bool fetchHourlySales(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                          QList<SageSalesDayDto>& outDays, QString& outError) const override;

    static QString ordersQuery(const QDateTime& from, const QDateTime& to, int page);
    static QDateTime dayWindowEnd(const QDate& date, const QDateTime& now);
    static QDateTime comparisonWindowEnd(const SageSalesPeriodRange& range, const QDateTime& previousDayWindowEnd,
                                         const QDateTime& currentDayWindowEnd);
    static QList<SageSalesBinDto> todayHourBins(const QList<SageSalesBinDto>& dayHourBins,
                                                const SageSalesPeriodRange& range);
    static bool addProductOrders(const QByteArray& body, const QDateTime& windowStart, const QDateTime& windowEnd,
                                 QSet<QString>& seenPackageNumbers, QList<SageSalesBinDto>& hourBins, bool& outHasNext,
                                 QString& outError);

private:
    bool requestAccessToken(const std::function<bool()>& isCanceled, QString& outAccessToken, QString& outError) const;
    bool fetchDay(const QString& accessToken, const QDate& date, const QDateTime& windowEnd,
                  const std::function<bool()>& isCanceled, QSet<QString>& seenPackageNumbers, SageSalesDayDto& outDay,
                  QString& outError) const;

private:
    QString m_host{};
    SageMallRequestLimiter& m_requestLimiter;
    const SageMallSettingsRepository& m_settingsRepository;
    std::function<QDateTime()> m_currentDateTime{};
};
