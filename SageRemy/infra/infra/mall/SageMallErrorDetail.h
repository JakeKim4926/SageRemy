#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "infra/mall/SageMallDefine.h"

#include <QString>

inline SageMallFetchErrorDto mallFetchError(SageMallServerResponseState serverResponseState, const QString& cause,
                                            const QString& detail)
{
    SageMallFetchErrorDto error;
    error.m_cause = cause;
    error.m_detail = detail;
    error.m_serverResponseState = serverResponseState;
    return error;
}

inline SageMallFetchErrorDto mallAppError(const QString& cause, const QString& detail)
{
    return mallFetchError(SageMallServerResponseState::NotApplicable, cause, detail);
}

inline SageMallFetchErrorDto mallAppError(const QString& cause, SageMall mall)
{
    return mallAppError(cause, SAGE_MALL_ERROR_MALL_DETAIL_FORMAT.arg(mallSectionName(mall)));
}

inline SageMallFetchErrorDto mallResponseValueError(const QString& cause, const QString& detail)
{
    return mallFetchError(SageMallServerResponseState::TooLong, cause, detail);
}

inline SageMallFetchErrorDto mallCombinedResponsesError(const QString& cause, const QString& detail)
{
    return mallFetchError(SageMallServerResponseState::Combined, cause, detail);
}

inline void appendMallErrorDetail(SageMallFetchErrorDto& error, const QString& addedDetail)
{
    error.m_detail = SageSalesFormatter::joinedErrorText(error.m_detail, addedDetail);
}

inline QString mallErrorLine(const SageMallFetchErrorDto& error)
{
    return SageSalesFormatter::joinedErrorText(error.m_cause, error.m_detail);
}
