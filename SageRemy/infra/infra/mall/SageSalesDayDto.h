#pragma once

#include "core/dashboard/SageSalesBinDto.h"

#include <QDate>
#include <QList>

struct SageSalesDayDto
{
    QDate m_date{};
    QList<SageSalesBinDto> m_hourBins{};
    bool m_isVisitorsProvided = true;
};

inline SageSalesBinDto daySum(const SageSalesDayDto& day)
{
    SageSalesBinDto sum;
    for (const SageSalesBinDto& hour : day.m_hourBins) {
        sum.m_visitors += hour.m_visitors;
        sum.m_productOrders += hour.m_productOrders;
        sum.m_refundedProductOrders += hour.m_refundedProductOrders;
        sum.m_paidProductAmount += hour.m_paidProductAmount;
        sum.m_refundedProductAmount += hour.m_refundedProductAmount;
        sum.m_shippingFee += hour.m_shippingFee;
    }
    return sum;
}
