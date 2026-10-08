#include "ui/widgets/SageSalesChartLegend.h"

#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageSeriesMarker.h"

#include <QFont>
#include <QFontMetrics>
#include <QLineF>
#include <QPainter>
#include <QPointF>
#include <QRect>
#include <QSizePolicy>

#include <algorithm>
#include <utility>

SageSalesChartLegend::SageSalesChartLegend(QWidget* parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

const QList<SageSalesLegendItem>& SageSalesChartLegend::items() const
{
    return m_items;
}

void SageSalesChartLegend::setItems(const QList<SageSalesLegendItem>& items)
{
    m_items = items;
    updateGeometry();
    update();
}

QSize SageSalesChartLegend::sizeHint() const
{
    int width = SAGE_NO_MARGIN;
    for (const SageSalesLegendItem& item : m_items) {
        width += itemWidth(item) + SAGE_CHART_LEGEND_GAP;
    }
    width = std::max(SAGE_NO_MARGIN, width - SAGE_CHART_LEGEND_GAP);
    const int textHeight = QFontMetrics(SageFontCatalog::font(SageFontRole::Caption)).height();
    return {width, std::max(SAGE_CHART_LEGEND_LINE_HEIGHT, textHeight)};
}

QSize SageSalesChartLegend::minimumSizeHint() const
{
    return sizeHint();
}

void SageSalesChartLegend::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const double centerY = static_cast<double>(height()) / SAGE_CENTER_DIVISOR;
    const QFont font = SageFontCatalog::font(SageFontRole::Caption);
    const QFontMetrics metrics(font);
    int left = SAGE_NO_MARGIN;
    for (const SageSalesLegendItem& item : std::as_const(m_items)) {
        painter.setPen(SageSeriesMarker::seriesPen(item.m_mall, item.m_lineColor));
        painter.drawLine(QLineF(left + SAGE_CHART_LEGEND_LINE_INSET, centerY,
                                left + SAGE_CHART_LEGEND_LINE_WIDTH - SAGE_CHART_LEGEND_LINE_INSET, centerY));
        const QPointF markerCenter(left + static_cast<double>(SAGE_CHART_LEGEND_LINE_WIDTH) / SAGE_CENTER_DIVISOR,
                                   centerY);
        SageSeriesMarker::paint(painter, item.m_mall, markerCenter, SAGE_CHART_MARKER_SIZE, item.m_markerColor);

        const int textLeft = left + SAGE_CHART_LEGEND_LINE_WIDTH + SAGE_CHART_LEGEND_TEXT_GAP;
        painter.setFont(font);
        painter.setPen(item.m_textColor);
        painter.drawText(QRect(textLeft, SAGE_NO_MARGIN, metrics.horizontalAdvance(item.m_text), height()),
                         Qt::AlignLeft | Qt::AlignVCenter, item.m_text);
        left += itemWidth(item) + SAGE_CHART_LEGEND_GAP;
    }
}

int SageSalesChartLegend::itemWidth(const SageSalesLegendItem& item)
{
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    return SAGE_CHART_LEGEND_LINE_WIDTH + SAGE_CHART_LEGEND_TEXT_GAP + metrics.horizontalAdvance(item.m_text);
}
