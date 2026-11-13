#include "ui/widgets/SageSalesChartLegend.h"

#include "SageDefine.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageSeriesMarker.h"

#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QHelpEvent>
#include <QLineF>
#include <QPainter>
#include <QPointF>
#include <QRect>
#include <QSizePolicy>
#include <QString>
#include <QStringList>
#include <QToolTip>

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
    QStringList fullTexts;
    for (const SageSalesLegendItem& item : std::as_const(m_items)) {
        fullTexts.append(item.m_text);
    }
    setAccessibleName(fullTexts.join(SAGE_SALES_LEGEND_ACCESSIBLE_SEPARATOR));
    updateGeometry();
    update();
}

bool SageSalesChartLegend::isCompact() const
{
    return m_isCompact;
}

void SageSalesChartLegend::setCompact(bool isCompact)
{
    if (m_isCompact == isCompact) {
        return;
    }
    m_isCompact = isCompact;
    updateGeometry();
    update();
}

int SageSalesChartLegend::fullWidth() const
{
    return legendWidth(false);
}

QStringList SageSalesChartLegend::texts() const
{
    QStringList shownTexts;
    for (const SageSalesLegendItem& item : m_items) {
        shownTexts.append(itemText(item, m_isCompact));
    }
    return shownTexts;
}

QString SageSalesChartLegend::toolTipAt(const QPoint& position) const
{
    const int index = itemIndexAt(position);
    if (!m_isCompact || index == SAGE_INDEX_NONE) {
        return QString();
    }
    const SageSalesLegendItem& item = m_items.at(index);
    if (item.m_text == item.m_name) {
        return QString();
    }
    return item.m_text;
}

QSize SageSalesChartLegend::sizeHint() const
{
    const int textHeight = QFontMetrics(SageFontCatalog::font(SageFontRole::Caption)).height();
    return {legendWidth(m_isCompact), std::max(SAGE_CHART_LEGEND_LINE_HEIGHT, textHeight)};
}

QSize SageSalesChartLegend::minimumSizeHint() const
{
    return sizeHint();
}

bool SageSalesChartLegend::event(QEvent* event)
{
    if (event->type() != QEvent::ToolTip) {
        return QWidget::event(event);
    }
    const QHelpEvent* helpEvent = static_cast<const QHelpEvent*>(event);
    const QString toolTip = toolTipAt(helpEvent->pos());
    if (toolTip.isEmpty()) {
        QToolTip::hideText();
        event->ignore();
        return true;
    }
    QToolTip::showText(helpEvent->globalPos(), toolTip, this, itemRect(itemIndexAt(helpEvent->pos())));
    return true;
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

        const QString text = itemText(item, m_isCompact);
        const int textLeft = left + SAGE_CHART_LEGEND_LINE_WIDTH + SAGE_CHART_LEGEND_TEXT_GAP;
        painter.setFont(font);
        painter.setPen(item.m_textColor);
        painter.drawText(QRect(textLeft, SAGE_NO_MARGIN, metrics.horizontalAdvance(text), height()),
                         Qt::AlignLeft | Qt::AlignVCenter, text);
        left += itemWidth(text) + SAGE_CHART_LEGEND_GAP;
    }
}

int SageSalesChartLegend::legendWidth(bool isCompact) const
{
    int width = SAGE_NO_MARGIN;
    for (const SageSalesLegendItem& item : m_items) {
        width += itemWidth(itemText(item, isCompact)) + SAGE_CHART_LEGEND_GAP;
    }
    return std::max(SAGE_NO_MARGIN, width - SAGE_CHART_LEGEND_GAP);
}

int SageSalesChartLegend::itemIndexAt(const QPoint& position) const
{
    for (int index = SAGE_FIRST_INDEX; index < m_items.size(); ++index) {
        if (itemRect(index).contains(position)) {
            return index;
        }
    }
    return SAGE_INDEX_NONE;
}

QRect SageSalesChartLegend::itemRect(int index) const
{
    int left = SAGE_NO_MARGIN;
    for (int previous = SAGE_FIRST_INDEX; previous < index; ++previous) {
        left += itemWidth(itemText(m_items.at(previous), m_isCompact)) + SAGE_CHART_LEGEND_GAP;
    }
    return {left, SAGE_NO_MARGIN, itemWidth(itemText(m_items.at(index), m_isCompact)), height()};
}

QString SageSalesChartLegend::itemText(const SageSalesLegendItem& item, bool isCompact)
{
    return isCompact ? item.m_name : item.m_text;
}

int SageSalesChartLegend::itemWidth(const QString& text)
{
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    return SAGE_CHART_LEGEND_LINE_WIDTH + SAGE_CHART_LEGEND_TEXT_GAP + metrics.horizontalAdvance(text);
}
