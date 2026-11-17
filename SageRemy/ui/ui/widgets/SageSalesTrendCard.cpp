#include "ui/widgets/SageSalesTrendCard.h"

#include "core/dashboard/SageSalesFormatter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageSeriesMarker.h"
#include "ui/widgets/SageSalesTrendChart.h"

#include <QResizeEvent>
#include <QSizePolicy>
#include <QString>

SageSalesTrendCard::SageSalesTrendCard(QWidget* parent)
    : SageTitledCard(QString(), SAGE_CHART_LEGEND_GAP, parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumHeight(SAGE_CHART_MIN_HEIGHT);
    createWidgets();
    createLayout();
    updateTitle();
}

const QList<SageSalesLegendItem>& SageSalesTrendCard::legendItems() const
{
    return m_legend->items();
}

SageSalesTrendChart& SageSalesTrendCard::chart()
{
    return *m_chart;
}

void SageSalesTrendCard::setPeriodRange(const SageSalesPeriodRange& range)
{
    m_binUnit = range.binUnit();
    m_chart->setPeriodRange(range);
    updateTitle();
    updateLegendMode();
}

void SageSalesTrendCard::setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses)
{
    m_metric = summary.metric();
    const SageMallSalesBoard board(summary, statuses);
    QList<SageSalesLegendItem> items;
    for (const SageMallSalesBoardRow& row : board.mallRows()) {
        items.append(legendItem(row));
    }
    m_legend->setItems(items);
    m_chart->setData(summary, statuses);
    updateTitle();
    updateLegendMode();
}

void SageSalesTrendCard::resizeEvent(QResizeEvent* event)
{
    SageTitledCard::resizeEvent(event);
    updateLegendMode();
}

void SageSalesTrendCard::createWidgets()
{
    m_legend = new SageSalesChartLegend(this);
    m_chart = new SageSalesTrendChart(this);
}

void SageSalesTrendCard::createLayout()
{
    addTitleWidget(m_legend);
    addBodyWidget(m_chart);
}

void SageSalesTrendCard::updateTitle()
{
    const QString titleFormat = m_binUnit == SageSalesBinUnit::Hour ? SAGE_UI_SALES_CHART_HOURLY_TITLE_FORMAT
                                                                    : SAGE_UI_SALES_CHART_DAILY_TITLE_FORMAT;
    setTitle(titleFormat.arg(SageSalesFormatter::metricLabel(m_metric)));
}

void SageSalesTrendCard::updateLegendMode()
{
    const int fullLegendSpan = SAGE_CHART_LEGEND_TITLE_GAP + m_legend->fullWidth();
    m_legend->setCompact(fullLegendSpan > titleSpareWidth());
}

SageSalesLegendItem SageSalesTrendCard::legendItem(const SageMallSalesBoardRow& row)
{
    const SageMall mall = row.m_status.m_mall;
    const SageMallSalesState state = row.m_status.m_state;
    const QString shortName = SageSalesFormatter::mallShortName(mall);
    SageSalesLegendItem item;
    item.m_mall = mall;
    item.m_name = shortName;
    if (state == SageMallSalesState::Normal) {
        item.m_text = shortName;
        item.m_lineColor = SageSeriesMarker::seriesColor(mall);
        item.m_markerColor = item.m_lineColor;
        item.m_textColor = SAGE_COLOR_TEXT;
    } else if (state == SageMallSalesState::Refreshing) {
        item.m_text = SAGE_UI_SALES_PAIR_FORMAT.arg(shortName, SAGE_UI_SALES_REFRESHING);
        item.m_lineColor = SAGE_COLOR_SERIES_REFRESHING;
        item.m_markerColor = SAGE_COLOR_SERIES_REFRESHING;
        item.m_textColor = SAGE_COLOR_SECONDARY_TEXT;
    } else {
        item.m_text = SAGE_UI_SALES_PAIR_FORMAT.arg(shortName, SageSalesFormatter::mallStateLabel(row.m_status));
        item.m_lineColor = SAGE_COLOR_LEGEND_LINE_INACTIVE;
        item.m_markerColor = SAGE_COLOR_SERIES_INACTIVE;
        item.m_textColor = SAGE_COLOR_SECONDARY_TEXT;
    }
    return item;
}
