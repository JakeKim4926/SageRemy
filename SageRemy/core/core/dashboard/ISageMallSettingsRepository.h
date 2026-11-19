#pragma once

#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBasis.h"

#include <QDateTime>
#include <QString>

#include <optional>

class ISageMallSettingsRepository
{
public:
    virtual ~ISageMallSettingsRepository() = default;

    virtual QString filePath() const = 0;
    virtual bool isLinked(SageMall mall) const = 0;
    virtual std::optional<QDateTime> lastSuccess(SageMall mall) const = 0;
    virtual bool saveLastSuccess(SageMall mall, const QDateTime& successTime, QString& outError) const = 0;
    virtual SageSalesBasis salesBasis() const = 0;
    virtual bool saveSalesBasis(const SageSalesBasis& basis, QString& outError) const = 0;
    virtual SageCafe24OrderPlaces cafe24OrderPlaces() const = 0;
    virtual bool saveCafe24OrderPlaces(const SageCafe24OrderPlaces& places, SageMallFetchErrorDto& outError) const = 0;
};
