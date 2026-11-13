#pragma once

#include "core/dashboard/SageDashboardDefine.h"

struct SageSalesBinDto
{
    double m_visitors = SAGE_SALES_EMPTY_VALUE;
    double m_productOrders = SAGE_SALES_EMPTY_VALUE;
    double m_refundedProductOrders = SAGE_SALES_EMPTY_VALUE;
    double m_paidProductAmount = SAGE_SALES_EMPTY_VALUE;
    double m_refundedProductAmount = SAGE_SALES_EMPTY_VALUE;
    double m_shippingFee = SAGE_SALES_EMPTY_VALUE;
};
