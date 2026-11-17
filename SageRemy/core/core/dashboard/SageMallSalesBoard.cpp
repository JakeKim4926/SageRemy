#include "core/dashboard/SageMallSalesBoard.h"

#include <algorithm>

SageMallSalesBoard::SageMallSalesBoard(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses)
{
    for (const SageMall mall : SAGE_MALLS) {
        SageMallSalesBoardRow row;
        row.m_status = statusOf(mall, statuses);
        for (const SageSalesSummaryEntry& entry : summary.rankedEntries()) {
            if (entry.m_mall == mall) {
                row.m_entry = entry;
                row.m_hasData = isDataState(row.m_status.m_state);
            }
        }
        if (!row.m_hasData && isDataState(row.m_status.m_state)) {
            row.m_status.m_state = SageMallSalesState::Loading;
        }
        m_mallRows.append(row);
    }
}

const QList<SageMallSalesBoardRow>& SageMallSalesBoard::mallRows() const
{
    return m_mallRows;
}

QList<SageMallSalesBoardRow> SageMallSalesBoard::rankedRows() const
{
    QList<SageMallSalesBoardRow> dataRows;
    QList<SageMallSalesBoardRow> noDataRows;
    for (const SageMallSalesBoardRow& row : m_mallRows) {
        if (row.m_hasData) {
            dataRows.append(row);
        } else {
            noDataRows.append(row);
        }
    }
    std::stable_sort(dataRows.begin(), dataRows.end(),
                     [](const SageMallSalesBoardRow& left, const SageMallSalesBoardRow& right) {
                         return left.m_entry.m_rank < right.m_entry.m_rank;
                     });
    dataRows.append(noDataRows);
    return dataRows;
}

QList<SageMall> SageMallSalesBoard::noDataMalls() const
{
    QList<SageMall> malls;
    for (const SageMallSalesBoardRow& row : m_mallRows) {
        if (!row.m_hasData) {
            malls.append(row.m_status.m_mall);
        }
    }
    return malls;
}

int SageMallSalesBoard::dataMallCount() const
{
    return static_cast<int>(std::count_if(m_mallRows.cbegin(), m_mallRows.cend(),
                                          [](const SageMallSalesBoardRow& row) { return row.m_hasData; }));
}

int SageMallSalesBoard::loadingMallCount() const
{
    return static_cast<int>(std::count_if(m_mallRows.cbegin(), m_mallRows.cend(), [](const SageMallSalesBoardRow& row) {
        return row.m_status.m_state == SageMallSalesState::Loading;
    }));
}

int SageMallSalesBoard::noDataMallCount(SageMallSalesState state) const
{
    return static_cast<int>(
        std::count_if(m_mallRows.cbegin(), m_mallRows.cend(), [state](const SageMallSalesBoardRow& row) {
            return !row.m_hasData && row.m_status.m_state == state;
        }));
}

int SageMallSalesBoard::noDataErrorMallCount(SageMallErrorKind errorKind) const
{
    return static_cast<int>(
        std::count_if(m_mallRows.cbegin(), m_mallRows.cend(), [errorKind](const SageMallSalesBoardRow& row) {
            return !row.m_hasData && row.m_status.m_state == SageMallSalesState::Error &&
                   row.m_status.m_errorKind == errorKind;
        }));
}

bool SageMallSalesBoard::isRefreshing() const
{
    return std::any_of(m_mallRows.cbegin(), m_mallRows.cend(), [](const SageMallSalesBoardRow& row) {
        return row.m_status.m_state == SageMallSalesState::Refreshing;
    });
}

SageMallSalesStatusDto SageMallSalesBoard::statusOf(SageMall mall, const QList<SageMallSalesStatusDto>& statuses)
{
    for (const SageMallSalesStatusDto& status : statuses) {
        if (status.m_mall == mall) {
            return status;
        }
    }
    SageMallSalesStatusDto status;
    status.m_mall = mall;
    return status;
}

bool SageMallSalesBoard::isDataState(SageMallSalesState state)
{
    return state == SageMallSalesState::Normal || state == SageMallSalesState::Refreshing;
}
