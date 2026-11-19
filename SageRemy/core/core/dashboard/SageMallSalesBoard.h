#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesSummary.h"

#include <QList>

struct SageMallSalesBoardRow
{
    SageMallSalesStatusDto m_status{};
    bool m_hasData = false;
    SageSalesSummaryEntry m_entry{};
};

class SageMallSalesBoard
{
public:
    SageMallSalesBoard() = default;
    SageMallSalesBoard(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses);

    const QList<SageMallSalesBoardRow>& mallRows() const;
    QList<SageMallSalesBoardRow> rankedRows() const;
    QList<SageMall> noDataMalls() const;
    int dataMallCount() const;
    int loadingMallCount() const;
    int noDataMallCount(SageMallSalesState state) const;
    int noDataErrorMallCount(SageMallErrorKind errorKind) const;
    bool isRefreshing() const;

private:
    static SageMallSalesStatusDto statusOf(SageMall mall, const QList<SageMallSalesStatusDto>& statuses);
    static bool isDataState(SageMallSalesState state);

private:
    QList<SageMallSalesBoardRow> m_mallRows{};
};
