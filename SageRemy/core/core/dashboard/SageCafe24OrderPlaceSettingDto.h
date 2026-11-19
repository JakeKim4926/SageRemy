#pragma once

#include "core/dashboard/SageCafe24OrderPlaces.h"

struct SageCafe24OrderPlaceSettingDto
{
    SageCafe24OrderPlaces m_places{};
    bool m_isNaverLinked = false;
    bool m_isCoupangLinked = false;
    bool m_hasFetchedSales = false;
};
