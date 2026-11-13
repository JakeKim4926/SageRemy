#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/db/SageDbConfig.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QDate>
#include <QList>
#include <QString>

class SageMallSalesRepository
{
public:
    explicit SageMallSalesRepository(const SageDbConfig& config);

    bool selectDays(SageMall mall, const QDate& firstDate, const QDate& lastDate, QList<SageSalesDayDto>& outDays,
                    QString& outError) const;
    bool saveDays(SageMall mall, const QList<SageSalesDayDto>& days, QString& outError) const;

private:
    SageDbConfig m_config{};
};
