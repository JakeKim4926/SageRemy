#include "core/dashboard/SageMallSalesBoard.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>
#include <QTest>
#include <QTime>

namespace {

SageMallSalesDto makeSales(SageMall mall, double revenue)
{
    SageSalesBinDto bin;
    bin.m_visitors = 1000.0;
    bin.m_productOrders = 10.0;
    bin.m_paidProductAmount = revenue;
    SageMallSalesDto sales;
    sales.m_mall = mall;
    sales.m_currentBins = {bin};
    sales.m_previousBins = {bin};
    return sales;
}

SageMallSalesStatusDto makeStatus(SageMall mall, SageMallSalesState state)
{
    SageMallSalesStatusDto status;
    status.m_mall = mall;
    status.m_state = state;
    return status;
}

SageSalesSummary revenueSummary(const QList<SageMallSalesDto>& salesList)
{
    return SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, salesList, SageSalesPeriodRange());
}

}

class SageMallSalesBoardTest : public QObject
{
    Q_OBJECT

private slots:
    void mallRowsKeepMallOrder();
    void normalAndRefreshingRowsHaveData();
    void rankedRowsPutDataRowsByRankThenOthersInMallOrder();
    void noDataMallsKeepMallOrder();
    void countsLoadingAndDataMalls();
    void countsNoDataMallsByState();
    void refreshingRowMarksBoardRefreshing();
    void missingStatusIsNormal();
    void dataStateWithoutSummaryEntryIsLoading();
    void statusFieldsAreKept();
};

void SageMallSalesBoardTest::mallRowsKeepMallOrder()
{
    const SageMallSalesBoard board(
        revenueSummary({makeSales(SageMall::Kurly, 300.0), makeSales(SageMall::Naver, 100.0)}), {});

    QCOMPARE(board.mallRows().size(), 4);
    QCOMPARE(board.mallRows().at(0).m_status.m_mall, SageMall::Naver);
    QCOMPARE(board.mallRows().at(1).m_status.m_mall, SageMall::Coupang);
    QCOMPARE(board.mallRows().at(2).m_status.m_mall, SageMall::Cafe24);
    QCOMPARE(board.mallRows().at(3).m_status.m_mall, SageMall::Kurly);
}

void SageMallSalesBoardTest::normalAndRefreshingRowsHaveData()
{
    const SageMallSalesBoard board(
        revenueSummary({makeSales(SageMall::Naver, 100.0), makeSales(SageMall::Coupang, 200.0),
                        makeSales(SageMall::Cafe24, 300.0)}),
        {makeStatus(SageMall::Naver, SageMallSalesState::Normal),
         makeStatus(SageMall::Coupang, SageMallSalesState::Refreshing),
         makeStatus(SageMall::Cafe24, SageMallSalesState::Error),
         makeStatus(SageMall::Kurly, SageMallSalesState::Unlinked)});

    QCOMPARE(board.mallRows().at(0).m_hasData, true);
    QCOMPARE(board.mallRows().at(0).m_entry.m_value, 100.0);
    QCOMPARE(board.mallRows().at(1).m_hasData, true);
    QCOMPARE(board.mallRows().at(2).m_hasData, false);
    QCOMPARE(board.mallRows().at(3).m_hasData, false);
}

void SageMallSalesBoardTest::rankedRowsPutDataRowsByRankThenOthersInMallOrder()
{
    const SageMallSalesBoard board(
        revenueSummary({makeSales(SageMall::Coupang, 100.0), makeSales(SageMall::Kurly, 300.0)}),
        {makeStatus(SageMall::Naver, SageMallSalesState::Error),
         makeStatus(SageMall::Cafe24, SageMallSalesState::Unlinked)});
    const QList<SageMallSalesBoardRow> rows = board.rankedRows();

    QCOMPARE(rows.size(), 4);
    QCOMPARE(rows.at(0).m_status.m_mall, SageMall::Kurly);
    QCOMPARE(rows.at(0).m_entry.m_rank, 1);
    QCOMPARE(rows.at(1).m_status.m_mall, SageMall::Coupang);
    QCOMPARE(rows.at(1).m_entry.m_rank, 2);
    QCOMPARE(rows.at(2).m_status.m_mall, SageMall::Naver);
    QCOMPARE(rows.at(3).m_status.m_mall, SageMall::Cafe24);
}

void SageMallSalesBoardTest::noDataMallsKeepMallOrder()
{
    const SageMallSalesBoard board(revenueSummary({makeSales(SageMall::Coupang, 100.0)}),
                                   {makeStatus(SageMall::Kurly, SageMallSalesState::Error),
                                    makeStatus(SageMall::Naver, SageMallSalesState::Unlinked),
                                    makeStatus(SageMall::Cafe24, SageMallSalesState::NotProvided)});

    QCOMPARE(board.noDataMalls(), QList<SageMall>({SageMall::Naver, SageMall::Cafe24, SageMall::Kurly}));
}

void SageMallSalesBoardTest::countsLoadingAndDataMalls()
{
    const SageMallSalesBoard board(revenueSummary({makeSales(SageMall::Naver, 100.0)}),
                                   {makeStatus(SageMall::Coupang, SageMallSalesState::Loading),
                                    makeStatus(SageMall::Cafe24, SageMallSalesState::Loading),
                                    makeStatus(SageMall::Kurly, SageMallSalesState::Error)});

    QCOMPARE(board.dataMallCount(), 1);
    QCOMPARE(board.loadingMallCount(), 2);
    QCOMPARE(board.isRefreshing(), false);
}

void SageMallSalesBoardTest::countsNoDataMallsByState()
{
    const SageMallSalesBoard board(revenueSummary({makeSales(SageMall::Cafe24, 100.0)}),
                                   {makeStatus(SageMall::Naver, SageMallSalesState::NotProvided),
                                    makeStatus(SageMall::Coupang, SageMallSalesState::NotProvided),
                                    makeStatus(SageMall::Cafe24, SageMallSalesState::Normal),
                                    makeStatus(SageMall::Kurly, SageMallSalesState::Unlinked)});

    QCOMPARE(board.noDataMallCount(SageMallSalesState::NotProvided), 2);
    QCOMPARE(board.noDataMallCount(SageMallSalesState::Unlinked), 1);
    QCOMPARE(board.noDataMallCount(SageMallSalesState::Normal), 0);
    QCOMPARE(board.noDataMallCount(SageMallSalesState::Loading), 0);

    const SageMallSalesBoard loadingBoard(revenueSummary({}), {});
    QCOMPARE(loadingBoard.noDataMallCount(SageMallSalesState::Loading), 4);
    QCOMPARE(loadingBoard.noDataMallCount(SageMallSalesState::Normal), 0);
}

void SageMallSalesBoardTest::refreshingRowMarksBoardRefreshing()
{
    const SageMallSalesBoard board(revenueSummary({makeSales(SageMall::Naver, 100.0)}),
                                   {makeStatus(SageMall::Naver, SageMallSalesState::Refreshing),
                                    makeStatus(SageMall::Coupang, SageMallSalesState::Error),
                                    makeStatus(SageMall::Cafe24, SageMallSalesState::Error),
                                    makeStatus(SageMall::Kurly, SageMallSalesState::Error)});

    QCOMPARE(board.isRefreshing(), true);
    QCOMPARE(board.loadingMallCount(), 0);
}

void SageMallSalesBoardTest::missingStatusIsNormal()
{
    const SageMallSalesBoard board(revenueSummary({makeSales(SageMall::Naver, 100.0)}), {});

    QCOMPARE(board.mallRows().at(0).m_status.m_state, SageMallSalesState::Normal);
    QCOMPARE(board.mallRows().at(0).m_hasData, true);
}

void SageMallSalesBoardTest::dataStateWithoutSummaryEntryIsLoading()
{
    const SageMallSalesBoard board(revenueSummary({}), {makeStatus(SageMall::Naver, SageMallSalesState::Normal),
                                                        makeStatus(SageMall::Coupang, SageMallSalesState::Refreshing)});

    QCOMPARE(board.mallRows().at(0).m_hasData, false);
    QCOMPARE(board.mallRows().at(0).m_status.m_state, SageMallSalesState::Loading);
    QCOMPARE(board.mallRows().at(1).m_status.m_state, SageMallSalesState::Loading);
    QCOMPARE(board.dataMallCount(), 0);
}

void SageMallSalesBoardTest::statusFieldsAreKept()
{
    SageMallSalesStatusDto status = makeStatus(SageMall::Cafe24, SageMallSalesState::Error);
    status.m_errorCause = QStringLiteral("인증 만료 (HTTP 401)");
    status.m_lastSuccess = QDateTime(QDate(2026, 10, 6), QTime(23, 10));
    const SageMallSalesBoard board(revenueSummary({}), {status});

    const SageMallSalesStatusDto& kept = board.mallRows().at(2).m_status;
    QCOMPARE(kept.m_errorCause, QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(kept.m_lastSuccess.value(), QDateTime(QDate(2026, 10, 6), QTime(23, 10)));
}

QTEST_GUILESS_MAIN(SageMallSalesBoardTest)

#include "SageMallSalesBoardTest.moc"
