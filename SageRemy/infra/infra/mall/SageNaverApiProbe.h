#pragma once

#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QDate>
#include <QJsonValue>
#include <QString>

#include <functional>

class SageMallProbeReport;
class SageMallRequestLimiter;

struct SageNaverProbePage
{
    int m_count = SAGE_MALL_PROBE_COUNT_NONE;
    bool m_hasNext = false;
    QJsonValue m_firstProductOrder{};
};

class SageNaverApiProbe
{
public:
    static bool run(const QString& host, const QString& accessToken, const QByteArray& tokenBody, const QDate& today,
                    SageMallRequestLimiter& limiter, const std::function<bool()>& isCanceled,
                    SageMallProbeReport& report);
    static QString ordersQuery(const QDate& payDate, int pageSize);
    static SageNaverProbePage readPage(const QByteArray& body);
};
