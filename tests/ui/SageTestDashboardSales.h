#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBinDto.h"

#include <QList>
#include <QString>

namespace SageTestDashboardSales {

inline SageSalesBinDto makeBin(double visitors, double orders, double revenue)
{
    SageSalesBinDto bin;
    bin.m_visitors = visitors;
    bin.m_orders = orders;
    bin.m_revenue = revenue;
    return bin;
}

inline SageMallSalesDto makeSales(SageMall mall, const SageSalesBinDto& currentBin, const SageSalesBinDto& previousBin,
                                  bool isVisitorsProvided = true)
{
    SageMallSalesDto sales;
    sales.m_mall = mall;
    sales.m_currentBins = {currentBin};
    sales.m_previousBins = {previousBin};
    sales.m_isVisitorsProvided = isVisitorsProvided;
    return sales;
}

inline QList<SageMallSalesDto> designMonthSales()
{
    return {
        makeSales(SageMall::Naver, makeBin(467532.99462812120, 13358.029831044854, 626226401.69842923),
                  makeBin(411305.65038488328, 11690.833977692404, 551950655.09333754)),
        makeSales(SageMall::Coupang, makeBin(298691.40124379034, 12219.664007478194, 378422560.03191644),
                  makeBin(286113.09211958665, 11717.758466384776, 367505469.34946626)),
        makeSales(SageMall::Cafe24, makeBin(87285.307234229404, 1551.5539491643981, 90918572.017841786),
                  makeBin(95531.543426880962, 1715.8259026821861, 101675507.12854403)),
        makeSales(SageMall::Kurly, makeBin(78784.682347837195, 2017.9894785719157, 56178044.463996299),
                  makeBin(67460.286012795928, 1750.7533694486058, 48699855.606199838), false),
    };
}

inline QList<SageMallSalesDto> designMonthSalesOf(const QList<SageMall>& malls)
{
    const QList<SageMallSalesDto> allSales = designMonthSales();
    QList<SageMallSalesDto> salesList;
    for (const SageMallSalesDto& sales : allSales) {
        if (malls.contains(sales.m_mall)) {
            salesList.append(sales);
        }
    }
    return salesList;
}

inline SageMallSalesStatusDto makeStatus(SageMall mall, SageMallSalesState state, const QString& errorCause = QString())
{
    SageMallSalesStatusDto status;
    status.m_mall = mall;
    status.m_state = state;
    status.m_errorCause = errorCause;
    return status;
}

inline QList<SageMallSalesStatusDto> statusesOf(SageMallSalesState naver, SageMallSalesState coupang,
                                                SageMallSalesState cafe24, SageMallSalesState kurly)
{
    return {makeStatus(SageMall::Naver, naver), makeStatus(SageMall::Coupang, coupang),
            makeStatus(SageMall::Cafe24, cafe24), makeStatus(SageMall::Kurly, kurly)};
}

inline QList<SageMallSalesStatusDto> allStatuses(SageMallSalesState state, const QString& errorCause = QString())
{
    return {makeStatus(SageMall::Naver, state, errorCause), makeStatus(SageMall::Coupang, state, errorCause),
            makeStatus(SageMall::Cafe24, state, errorCause), makeStatus(SageMall::Kurly, state, errorCause)};
}

}
