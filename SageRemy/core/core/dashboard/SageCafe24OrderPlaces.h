#pragma once

struct SageCafe24OrderPlaces
{
    bool m_isSmartstoreIncluded = false;
    bool m_isCoupangIncluded = false;
    bool m_isOtherMarketIncluded = true;

    bool operator==(const SageCafe24OrderPlaces& other) const = default;
};
