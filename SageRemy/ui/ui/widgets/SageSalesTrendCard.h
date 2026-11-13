#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesBoard.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/widgets/SageSalesChartLegend.h"
#include "ui/widgets/SageTitledCard.h"

#include <QList>

class QResizeEvent;
class QWidget;
class SageSalesTrendChart;

class SageSalesTrendCard : public SageTitledCard
{
    Q_OBJECT

public:
    explicit SageSalesTrendCard(QWidget* parent = nullptr);

    const QList<SageSalesLegendItem>& legendItems() const;
    SageSalesTrendChart& chart();
    void setPeriodRange(const SageSalesPeriodRange& range);
    void setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void createWidgets();
    void createLayout();
    void updateTitle();
    void updateLegendMode();
    static SageSalesLegendItem legendItem(const SageMallSalesBoardRow& row);

private:
    SageSalesChartLegend* m_legend = nullptr;
    SageSalesTrendChart* m_chart = nullptr;
    SageSalesMetric m_metric = SageSalesMetric::Revenue;
    SageSalesBinUnit m_binUnit = SageSalesBinUnit::Day;
};
