#pragma once

#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/mall/ISageMallHourlySalesSource.h"
#include "infra/mall/SageHourlySalesRequest.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QList>
#include <QMutex>
#include <QSet>
#include <QString>

#include <functional>
#include <optional>

class SageMallDataCheckLog;
class SageMallRequestLimiter;
class SageMallSettingsRepository;
struct SageMallDataCheckNoteDto;
struct SageMallHttpReply;

struct SageNaverAccessToken
{
    QString m_value{};
    bool m_isReused = false;
};

class SageNaverMallSalesSource : public ISageMallHourlySalesSource
{
public:
    SageNaverMallSalesSource(const QString& host, SageMallRequestLimiter& requestLimiter,
                             const SageMallSettingsRepository& settingsRepository,
                             const SageMallDataCheckLog& dataCheckLog);

    bool canProvideVisitors() const override;
    bool canDeductAllRefunds() const override;
    bool fetchHourlySales(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                          QList<SageSalesDayDto>& outDays, SageMallFetchErrorDto& outError) const override;

    static QString ordersQuery(const QDateTime& from, const QDateTime& to, int page);
    static bool addProductOrders(const QByteArray& body, const QDateTime& windowStart, const QDateTime& windowEnd,
                                 QSet<QString>& seenPackageNumbers, QList<SageSalesBinDto>& hourBins, bool& outHasNext,
                                 QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError);
    static std::optional<qint64> accessTokenReuseMs(const QByteArray& tokenBody);

private:
    bool fetchDays(const SageHourlySalesRequest& request, const std::function<bool()>& isCanceled,
                   QList<SageSalesDayDto>& outDays, QList<SageMallDataCheckNoteDto>& dataCheckNotes,
                   SageMallFetchErrorDto& outError) const;
    bool readCredentials(QString& outClientId, QString& outClientSecret, SageMallFetchErrorDto& outError) const;
    bool acquireAccessToken(const std::function<bool()>& isCanceled, SageNaverAccessToken& outAccessToken,
                            SageMallFetchErrorDto& outError) const;
    bool renewAccessToken(const std::function<bool()>& isCanceled, SageNaverAccessToken& accessToken,
                          SageMallFetchErrorDto& outError) const;
    bool requestAccessToken(const QString& clientId, const QString& clientSecret,
                            const std::function<bool()>& isCanceled, SageNaverAccessToken& outAccessToken,
                            SageMallFetchErrorDto& outError) const;
    std::optional<QString> rememberedAccessToken(const QString& clientId, const QString& clientSecret) const;
    void rememberAccessToken(const QString& accessToken, const QString& clientId, const QString& clientSecret,
                             qint64 reuseMs) const;
    void forgetAccessToken(const QString& rejectedAccessToken) const;
    SageMallHttpReply requestOrdersPage(const QString& accessToken, const QString& query,
                                        const std::function<bool()>& isCanceled) const;
    bool fetchDay(SageNaverAccessToken& accessToken, const QDate& date, const QDateTime& windowEnd,
                  const std::function<bool()>& isCanceled, QSet<QString>& seenPackageNumbers, SageSalesDayDto& outDay,
                  QList<SageMallDataCheckNoteDto>& dataCheckNotes, SageMallFetchErrorDto& outError) const;

private:
    QString m_host{};
    SageMallRequestLimiter& m_requestLimiter;
    const SageMallSettingsRepository& m_settingsRepository;
    const SageMallDataCheckLog& m_dataCheckLog;
    mutable QMutex m_rememberedAccessTokenMutex{};
    mutable QString m_rememberedAccessToken{};
    mutable QString m_rememberedClientId{};
    mutable QString m_rememberedClientSecret{};
    mutable QDeadlineTimer m_rememberedAccessTokenDeadline{};
};
