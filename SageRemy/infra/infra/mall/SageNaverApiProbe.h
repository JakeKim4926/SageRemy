#pragma once

#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QDate>
#include <QJsonValue>
#include <QString>

class SageMallProbeReport;

struct SageNaverProbePage
{
    int m_count = SAGE_MALL_PROBE_COUNT_NONE;
    bool m_hasNext = false;
    QJsonValue m_firstProductOrder{};
};

class SageNaverApiProbe
{
public:
    static void run(const QString& accessToken, const QByteArray& tokenBody, const QDate& today,
                    SageMallProbeReport& report);
    static QString ordersQuery(const QDate& payDate, int pageSize);
    static SageNaverProbePage readPage(const QByteArray& body);
};
