#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>

struct SageMallConnectionField
{
    QString m_label{};
    bool m_isSecret = false;
    bool m_isAuthorizationCode = false;
};

struct SageMallProbeFileDto
{
    QString m_fileName{};
    QString m_error{};
    bool m_isSaved = false;
};

struct SageMallCredentialsSaveDto
{
    QString m_error{};
    bool m_isSaved = false;
};

class ISageMallConnectionChecker
{
public:
    virtual ~ISageMallConnectionChecker() = default;

    virtual SageMall mall() const = 0;
    virtual QString title() const = 0;
    virtual QList<SageMallConnectionField> fields() const = 0;
    virtual bool hasAuthorizationStep() const = 0;
    virtual bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const = 0;
    virtual bool check(const QStringList& values, const std::function<bool()>& isCanceled,
                       SageMallProbeFileDto& outProbeFile, SageMallCredentialsSaveDto& outCredentialsSave,
                       QString& outError) const = 0;
};
