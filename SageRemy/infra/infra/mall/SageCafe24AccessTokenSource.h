#pragma once

#include <QByteArray>
#include <QDeadlineTimer>
#include <QMap>
#include <QMutex>
#include <QString>
#include <QUrl>

#include <functional>
#include <optional>

class SageMallRequestLimiter;
class SageMallSettingsRepository;
struct SageMallFetchErrorDto;
struct SageMallHttpReply;

enum class SageCafe24TokenFailure
{
    None,
    Other,
    AuthExpired,
    CredentialsSaveFailed
};

struct SageCafe24Keys
{
    QString m_mallId{};
    QString m_clientId{};
    QString m_clientSecret{};

    bool operator==(const SageCafe24Keys& other) const = default;
};

struct SageCafe24AccessToken
{
    QString m_value{};
    QString m_mallId{};
    bool m_isReused = false;
};

struct SageCafe24UnsavedRefreshToken
{
    SageCafe24Keys m_keys{};
    QString m_replacedRefreshToken{};
    QMap<QString, QString> m_credentials{};
};

class SageCafe24AccessTokenSource
{
public:
    SageCafe24AccessTokenSource(const std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl,
                                                         QString& outError)>& buildApiUrl,
                                SageMallRequestLimiter& requestLimiter,
                                const SageMallSettingsRepository& settingsRepository);

    bool accessToken(const std::function<bool()>& isCanceled, SageCafe24AccessToken& outAccessToken,
                     SageMallFetchErrorDto& outError) const;
    bool renewAccessToken(const QString& rejectedAccessToken, const std::function<bool()>& isCanceled,
                          SageCafe24AccessToken& outAccessToken, SageCafe24TokenFailure& outFailure,
                          SageMallFetchErrorDto& outError) const;

    static std::optional<qint64> accessTokenReuseMs(const QByteArray& tokenBody);
    static bool isInvalidGrant(const SageMallHttpReply& reply);

private:
    bool readKeys(SageCafe24Keys& outKeys, SageMallFetchErrorDto& outError) const;
    bool provideAccessToken(const std::optional<QString>& rejectedAccessToken, const std::function<bool()>& isCanceled,
                            SageCafe24AccessToken& outAccessToken, SageCafe24TokenFailure& outFailure,
                            SageMallFetchErrorDto& outError) const;
    bool saveUnsavedRefreshToken(const SageCafe24Keys& keys, SageMallFetchErrorDto& outError) const;
    QString storedRefreshToken() const;
    std::optional<QString> rememberedAccessToken(const SageCafe24Keys& keys) const;
    bool requestAccessToken(const SageCafe24Keys& keys, const std::function<bool()>& isCanceled,
                            SageCafe24AccessToken& outAccessToken, SageCafe24TokenFailure& outFailure,
                            SageMallFetchErrorDto& outError) const;
    void markRefreshTokenRejected(const QString& rejectedRefreshToken) const;
    void rememberAccessToken(const SageCafe24Keys& keys, const QString& accessToken, const QByteArray& tokenBody) const;
    SageMallHttpReply requestTokenRenewal(const QUrl& tokenUrl, const SageCafe24Keys& keys, const QString& refreshToken,
                                          const std::function<bool()>& isCanceled) const;

private:
    std::function<bool(const QString& mallId, const QString& path, QUrl& outUrl, QString& outError)> m_buildApiUrl{};
    SageMallRequestLimiter& m_requestLimiter;
    const SageMallSettingsRepository& m_settingsRepository;
    mutable QMutex m_accessTokenMutex{};
    mutable QString m_rememberedAccessToken{};
    mutable SageCafe24Keys m_rememberedKeys{};
    mutable QDeadlineTimer m_rememberedAccessTokenDeadline{};
    mutable std::optional<SageCafe24UnsavedRefreshToken> m_unsavedRefreshToken{};
};
