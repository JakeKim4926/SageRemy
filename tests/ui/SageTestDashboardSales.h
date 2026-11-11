#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBinDto.h"

#include <QDate>
#include <QList>
#include <QString>

#include <algorithm>

namespace SageTestDashboardSales {

struct SageTestDesignMall
{
    SageMall m_mall = SageMall::Naver;
    double m_visitors = 0.0;
    double m_conversion = 0.0;
    double m_averageOrderValue = 0.0;
    double m_trend = 0.0;
    double m_weekendChange = 0.0;
    qint64 m_seed = 0;
    bool m_isVisitorsProvided = true;
};

struct SageTestDesignSeries
{
    QList<SageSalesBinDto> m_days{};
    QList<double> m_todayNoise{};
    QList<double> m_yesterdayNoise{};
};

class SageTestDesignRandom
{
public:
    explicit SageTestDesignRandom(qint64 seed)
        : m_state((seed * 7919) % 2147483647)
    {
    }

    double next()
    {
        m_state = (m_state * 16807) % 2147483647;
        return static_cast<double>(m_state - 1) / 2147483646.0;
    }

private:
    qint64 m_state = 0;
};

inline const QDate SAGE_TEST_DESIGN_TODAY(2026, 10, 7);
inline const QList<double> SAGE_TEST_DESIGN_HOUR_WEIGHTS = {1.0, 0.6, 0.4, 0.3, 0.3, 0.4, 0.8, 1.4, 2.0, 2.6, 3.0, 3.2,
                                                            3.6, 3.3, 3.1, 3.0, 3.2, 3.6, 4.0, 4.6, 5.2, 5.0, 3.6, 2.0};
inline const QList<SageTestDesignMall> SAGE_TEST_DESIGN_MALLS = {
    {SageMall::Naver, 14200.0, 0.029, 46800.0, 0.004, 0.10, 11, true},
    {SageMall::Coupang, 9600.0, 0.041, 31200.0, 0.002, 0.06, 23, true},
    {SageMall::Cafe24, 3100.0, 0.018, 58400.0, -0.003, -0.08, 37, true},
    {SageMall::Kurly, 2400.0, 0.026, 27500.0, 0.005, 0.04, 41, false},
};

inline SageTestDesignSeries designSeries(const SageTestDesignMall& mall)
{
    SageTestDesignRandom random(mall.m_seed);
    SageTestDesignSeries series;
    for (int dayIndex = 0; dayIndex <= 60; ++dayIndex) {
        const int dayOfWeek = SAGE_TEST_DESIGN_TODAY.addDays(dayIndex - 60).dayOfWeek();
        const double weekend = dayOfWeek == Qt::Saturday || dayOfWeek == Qt::Sunday ? 1.0 + mall.m_weekendChange : 1.0;
        SageSalesBinDto day;
        day.m_visitors =
            mall.m_visitors * (1.0 + mall.m_trend * (dayIndex - 30)) * weekend * (1.0 + (random.next() - 0.5) * 0.16);
        day.m_productOrders = day.m_visitors * mall.m_conversion * (1.0 + (random.next() - 0.5) * 0.2);
        day.m_paidProductAmount = day.m_productOrders * mall.m_averageOrderValue * (1.0 + (random.next() - 0.5) * 0.12);
        series.m_days.append(day);
    }
    for (int hour = 0; hour < SAGE_TEST_DESIGN_HOUR_WEIGHTS.size(); ++hour) {
        series.m_todayNoise.append(1.0 + (random.next() - 0.5) * 0.3);
    }
    for (int hour = 0; hour < SAGE_TEST_DESIGN_HOUR_WEIGHTS.size(); ++hour) {
        series.m_yesterdayNoise.append(1.0 + (random.next() - 0.5) * 0.3);
    }
    return series;
}

inline QList<SageSalesBinDto> designHourBins(const SageSalesBinDto& day, const QList<double>& noise, int lastHour,
                                             int lastMinute)
{
    double weightSum = 0.0;
    for (const double weight : SAGE_TEST_DESIGN_HOUR_WEIGHTS) {
        weightSum += weight;
    }
    const double lastFraction = std::max(lastMinute / 60.0, 0.05);
    QList<SageSalesBinDto> bins;
    for (int hour = 0; hour <= lastHour; ++hour) {
        const double fraction =
            (SAGE_TEST_DESIGN_HOUR_WEIGHTS.at(hour) / weightSum) * (hour == lastHour ? lastFraction : 1.0);
        SageSalesBinDto bin;
        bin.m_visitors = day.m_visitors * fraction;
        bin.m_productOrders = day.m_productOrders * fraction * noise.at(hour);
        bin.m_paidProductAmount = day.m_paidProductAmount * fraction * noise.at(hour);
        bins.append(bin);
    }
    return bins;
}

inline QList<SageMallSalesDto> designRecentSales(int dayCount, const QList<SageMall>& malls = SAGE_MALLS)
{
    QList<SageMallSalesDto> salesList;
    for (const SageTestDesignMall& mall : SAGE_TEST_DESIGN_MALLS) {
        if (!malls.contains(mall.m_mall)) {
            continue;
        }
        const SageTestDesignSeries series = designSeries(mall);
        SageMallSalesDto sales;
        sales.m_mall = mall.m_mall;
        sales.m_isVisitorsProvided = mall.m_isVisitorsProvided;
        sales.m_currentBins = series.m_days.mid(60 - dayCount, dayCount);
        sales.m_previousBins = series.m_days.mid(60 - dayCount - dayCount, dayCount);
        salesList.append(sales);
    }
    return salesList;
}

inline QList<SageMallSalesDto> designTodaySales(int hour, int minute, const QList<SageMall>& malls = SAGE_MALLS)
{
    QList<SageMallSalesDto> salesList;
    for (const SageTestDesignMall& mall : SAGE_TEST_DESIGN_MALLS) {
        if (!malls.contains(mall.m_mall)) {
            continue;
        }
        const SageTestDesignSeries series = designSeries(mall);
        SageMallSalesDto sales;
        sales.m_mall = mall.m_mall;
        sales.m_isVisitorsProvided = mall.m_isVisitorsProvided;
        sales.m_currentBins = designHourBins(series.m_days.at(60), series.m_todayNoise, hour, minute);
        sales.m_previousBins = designHourBins(series.m_days.at(59), series.m_yesterdayNoise, hour, minute);
        salesList.append(sales);
    }
    return salesList;
}

inline SageSalesBinDto makeBin(double visitors, double orders, double revenue)
{
    SageSalesBinDto bin;
    bin.m_visitors = visitors;
    bin.m_productOrders = orders;
    bin.m_paidProductAmount = revenue;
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
