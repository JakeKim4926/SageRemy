#pragma once

struct SageSalesBasis
{
    bool m_isRefundDeducted = true;
    bool m_isShippingFeeIncluded = false;

    bool operator==(const SageSalesBasis& other) const = default;
};
