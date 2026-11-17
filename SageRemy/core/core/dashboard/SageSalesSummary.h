#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesBinDto.h"

#include <QList>

struct SageSalesSummaryEntry
{
    SageMall m_mall = SageMall::Naver;
    double m_value = SAGE_SALES_EMPTY_VALUE;
    double m_previousValue = SAGE_SALES_EMPTY_VALUE;
    double m_change = SAGE_SALES_EMPTY_VALUE;
    double m_sharePercent = SAGE_SALES_EMPTY_VALUE;
    double m_differenceFromTotal = SAGE_SALES_EMPTY_VALUE;
    QList<double> m_series{};
    int m_rank = SAGE_SALES_RANK_NONE;
};

class SageSalesSummary
{
public:
    SageSalesSummary(SageSalesMetric metric, const SageSalesBasis& basis, const QList<SageMallSalesDto>& salesList);

    static double calculateMetric(SageSalesMetric metric, const SageSalesBasis& basis,
                                  const QList<SageSalesBinDto>& bins);
    static QList<double> calculateSeries(SageSalesMetric metric, const SageSalesBasis& basis,
                                         const QList<SageSalesBinDto>& bins);
    static double calculateChange(SageSalesMetric metric, double currentValue, double previousValue);
    static bool isAdditiveMetric(SageSalesMetric metric);
    static bool isVisitorsMetric(SageSalesMetric metric);
    static bool isRefundDeductibleMetric(SageSalesMetric metric);
    static bool isShippingFeeIncludableMetric(SageSalesMetric metric);

    SageSalesMetric metric() const;
    bool isRefundDeducted() const;
    bool hasData() const;
    double total() const;
    double previousTotal() const;
    double totalChange() const;
    const QList<double>& totalSeries() const;
    const QList<SageSalesSummaryEntry>& rankedEntries() const;
    const QList<SageMall>& excludedMalls() const;

private:
    void addEntries(const QList<SageMallSalesDto>& includedSales);
    void addTotalSeries(const QList<SageMallSalesDto>& includedSales);
    void rankEntries();

private:
    SageSalesMetric m_metric = SageSalesMetric::Revenue;
    SageSalesBasis m_basis{};
    double m_total = SAGE_SALES_EMPTY_VALUE;
    double m_previousTotal = SAGE_SALES_EMPTY_VALUE;
    QList<double> m_totalSeries{};
    QList<SageSalesSummaryEntry> m_rankedEntries{};
    QList<SageMall> m_excludedMalls{};
};
