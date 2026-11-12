#pragma once

#include "core/dashboard/ISageMallSalesSource.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesRequest.h"
#include "infra/mall/SageSalesDayDto.h"

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QString>

#include <functional>

class ISageMallHourlySalesSource;
class SageMallSalesRepository;

class SageStoredMallSalesSource : public ISageMallSalesSource
{
public:
    SageStoredMallSalesSource(const ISageMallHourlySalesSource& mallSource, const SageMallSalesRepository& repository,
                              const std::function<QDateTime()>& currentDateTime);

    bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, QString& outError) const override;

private:
    bool fetchDueDays(SageMall mall, const QList<QDate>& dates, const QMap<QDate, SageSalesDayDto>& storedDays,
                      const QDate& today, const std::function<bool()>& isCanceled, QList<SageSalesDayDto>& outDays,
                      QString& outError) const;

private:
    const ISageMallHourlySalesSource& m_mallSource;
    const SageMallSalesRepository& m_repository;
    std::function<QDateTime()> m_currentDateTime{};
};
