#include "core/dashboard/SageSalesSummary.h"

#include "SageDefine.h"

#include <algorithm>

namespace {

const SageMallSalesDto* findMallSales(const QList<SageMallSalesDto>& salesList, SageMall mall)
{
    for (const SageMallSalesDto& sales : salesList) {
        if (sales.m_mall == mall) {
            return &sales;
        }
    }
    return nullptr;
}

}

SageSalesSummary::SageSalesSummary(SageSalesMetric metric, const SageSalesBasis& basis,
                                   const QList<SageMallSalesDto>& salesList, const SageSalesPeriodRange& range)
    : m_metric(metric)
    , m_basis(basis)
    , m_comparisonScope(metricComparisonScope(metric, range))
{
    QList<SageMallSalesDto> includedSales;
    for (const SageMall mall : SAGE_MALLS) {
        const SageMallSalesDto* sales = findMallSales(salesList, mall);
        if (sales == nullptr || (isVisitorsMetric(metric) && !sales->m_isVisitorsProvided)) {
            m_excludedMalls.append(mall);
            continue;
        }
        includedSales.append(*sales);
    }

    addEntries(includedSales);
    rankEntries();
}

double SageSalesSummary::calculateMetric(SageSalesMetric metric, const SageSalesBasis& basis,
                                         const QList<SageSalesBinDto>& bins)
{
    double visitors = SAGE_SALES_EMPTY_VALUE;
    double productOrders = SAGE_SALES_EMPTY_VALUE;
    double refundedProductOrders = SAGE_SALES_EMPTY_VALUE;
    double paidProductAmount = SAGE_SALES_EMPTY_VALUE;
    double refundedProductAmount = SAGE_SALES_EMPTY_VALUE;
    double shippingFee = SAGE_SALES_EMPTY_VALUE;
    for (const SageSalesBinDto& bin : bins) {
        visitors += bin.m_visitors;
        productOrders += bin.m_productOrders;
        refundedProductOrders += bin.m_refundedProductOrders;
        paidProductAmount += bin.m_paidProductAmount;
        refundedProductAmount += bin.m_refundedProductAmount;
        shippingFee += bin.m_shippingFee;
    }

    const bool isRefundDeducted = basis.m_isRefundDeducted && isRefundDeductibleMetric(metric);
    const bool isShippingFeeIncluded = basis.m_isShippingFeeIncluded && isShippingFeeIncludableMetric(metric);
    const double orders = isRefundDeducted ? productOrders - refundedProductOrders : productOrders;
    const double productAmount = isRefundDeducted ? paidProductAmount - refundedProductAmount : paidProductAmount;
    const double amount = isShippingFeeIncluded ? productAmount + shippingFee : productAmount;

    if (metric == SageSalesMetric::Revenue) {
        return amount;
    }
    if (metric == SageSalesMetric::Visitors) {
        return visitors;
    }
    if (metric == SageSalesMetric::AverageOrderValue) {
        return orders != SAGE_SALES_EMPTY_VALUE ? amount / orders : SAGE_SALES_EMPTY_VALUE;
    }
    if (visitors == SAGE_SALES_EMPTY_VALUE) {
        return SAGE_SALES_EMPTY_VALUE;
    }
    const double conversionRatio = orders / visitors;
    return conversionRatio * SAGE_PERCENT_SCALE;
}

QList<double> SageSalesSummary::calculateSeries(SageSalesMetric metric, const SageSalesBasis& basis,
                                                const QList<SageSalesBinDto>& bins)
{
    QList<double> series;
    for (const SageSalesBinDto& bin : bins) {
        series.append(calculateMetric(metric, basis, {bin}));
    }
    return series;
}

double SageSalesSummary::calculateChange(SageSalesMetric metric, double currentValue, double previousValue)
{
    if (metric == SageSalesMetric::ConversionRate) {
        return currentValue - previousValue;
    }
    if (previousValue == SAGE_SALES_EMPTY_VALUE) {
        return SAGE_SALES_EMPTY_VALUE;
    }
    const double growthRatio = currentValue / previousValue - SAGE_SALES_RATIO_ONE;
    return growthRatio * SAGE_PERCENT_SCALE;
}

bool SageSalesSummary::isAdditiveMetric(SageSalesMetric metric)
{
    return metric == SageSalesMetric::Revenue || metric == SageSalesMetric::Visitors;
}

bool SageSalesSummary::isVisitorsMetric(SageSalesMetric metric)
{
    return metric == SageSalesMetric::Visitors || metric == SageSalesMetric::ConversionRate;
}

bool SageSalesSummary::isRefundDeductibleMetric(SageSalesMetric metric)
{
    return metric != SageSalesMetric::Visitors;
}

bool SageSalesSummary::isShippingFeeIncludableMetric(SageSalesMetric metric)
{
    return metric == SageSalesMetric::Revenue;
}

SageSalesComparisonScope SageSalesSummary::metricComparisonScope(SageSalesMetric metric,
                                                                 const SageSalesPeriodRange& range)
{
    if (!isVisitorsMetric(metric)) {
        return SageSalesComparisonScope::WholeRange;
    }
    return range.visitorComparisonScope();
}

SageSalesMetric SageSalesSummary::metric() const
{
    return m_metric;
}

bool SageSalesSummary::isRefundDeducted() const
{
    return m_basis.m_isRefundDeducted && isRefundDeductibleMetric(m_metric);
}

bool SageSalesSummary::hasData() const
{
    return !m_rankedEntries.isEmpty();
}

bool SageSalesSummary::isChangeComparable() const
{
    return m_comparisonScope != SageSalesComparisonScope::NoCompletedHour;
}

double SageSalesSummary::total() const
{
    return m_total;
}

double SageSalesSummary::previousTotal() const
{
    return m_previousTotal;
}

double SageSalesSummary::totalChange() const
{
    return comparableChange(m_total, m_previousTotal);
}

const QList<double>& SageSalesSummary::totalSeries() const
{
    return m_totalSeries;
}

const QList<SageSalesSummaryEntry>& SageSalesSummary::rankedEntries() const
{
    return m_rankedEntries;
}

const QList<SageMall>& SageSalesSummary::excludedMalls() const
{
    return m_excludedMalls;
}

void SageSalesSummary::addEntries(const QList<SageMallSalesDto>& includedSales)
{
    QList<SageSalesBinDto> currentBins;
    QList<SageSalesBinDto> previousBins;
    for (const SageMallSalesDto& sales : includedSales) {
        currentBins.append(comparedBins(sales.m_currentBins));
        previousBins.append(comparedBins(sales.m_previousBins));
    }
    m_total = calculateMetric(m_metric, m_basis, currentBins);
    m_previousTotal = calculateMetric(m_metric, m_basis, previousBins);
    addTotalSeries(includedSales);

    for (const SageMallSalesDto& sales : includedSales) {
        SageSalesSummaryEntry entry;
        entry.m_mall = sales.m_mall;
        entry.m_value = calculateMetric(m_metric, m_basis, comparedBins(sales.m_currentBins));
        entry.m_previousValue = calculateMetric(m_metric, m_basis, comparedBins(sales.m_previousBins));
        entry.m_change = comparableChange(entry.m_value, entry.m_previousValue);
        entry.m_series = calculateSeries(m_metric, m_basis, sales.m_currentBins);
        if (m_total != SAGE_SALES_EMPTY_VALUE) {
            const double shareRatio = entry.m_value / m_total;
            entry.m_sharePercent = shareRatio * SAGE_PERCENT_SCALE;
        }
        entry.m_differenceFromTotal = m_metric == SageSalesMetric::ConversionRate
                                          ? entry.m_value - m_total
                                          : calculateChange(m_metric, entry.m_value, m_total);
        m_rankedEntries.append(entry);
    }
}

void SageSalesSummary::addTotalSeries(const QList<SageMallSalesDto>& includedSales)
{
    qsizetype binCount = SAGE_SALES_BIN_COUNT_NONE;
    for (const SageMallSalesDto& sales : includedSales) {
        binCount = std::max(binCount, sales.m_currentBins.size());
    }
    for (qsizetype binIndex = SAGE_FIRST_INDEX; binIndex < binCount; ++binIndex) {
        QList<SageSalesBinDto> binsAtIndex;
        for (const SageMallSalesDto& sales : includedSales) {
            if (binIndex < sales.m_currentBins.size()) {
                binsAtIndex.append(sales.m_currentBins.at(binIndex));
            }
        }
        m_totalSeries.append(calculateMetric(m_metric, m_basis, binsAtIndex));
    }
}

void SageSalesSummary::rankEntries()
{
    std::stable_sort(m_rankedEntries.begin(), m_rankedEntries.end(),
                     [](const SageSalesSummaryEntry& left, const SageSalesSummaryEntry& right) {
                         return left.m_value > right.m_value;
                     });

    int rank = SAGE_SALES_FIRST_RANK;
    for (SageSalesSummaryEntry& entry : m_rankedEntries) {
        entry.m_rank = rank;
        ++rank;
    }
}

QList<SageSalesBinDto> SageSalesSummary::comparedBins(const QList<SageSalesBinDto>& bins) const
{
    if (m_comparisonScope != SageSalesComparisonScope::CompletedHours || bins.isEmpty()) {
        return bins;
    }
    return bins.first(bins.size() - SAGE_LAST_INDEX_OFFSET);
}

double SageSalesSummary::comparableChange(double currentValue, double previousValue) const
{
    if (!isChangeComparable()) {
        return SAGE_SALES_EMPTY_VALUE;
    }
    return calculateChange(m_metric, currentValue, previousValue);
}
