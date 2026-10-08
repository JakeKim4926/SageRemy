#include "ui/widgets/SageSalesChartTooltip.h"

#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageSeriesMarker.h"

#include <QBrush>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPointF>
#include <QRect>
#include <qdrawutil.h>

#include <algorithm>
#include <utility>

SageSalesChartTooltip::SageSalesChartTooltip(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
    hide();
}

QString SageSalesChartTooltip::title() const
{
    return m_title;
}

QString SageSalesChartTooltip::caption() const
{
    return m_caption;
}

const QList<SageSalesTooltipRow>& SageSalesChartTooltip::rows() const
{
    return m_rows;
}

void SageSalesChartTooltip::setContent(const QString& title, const QString& caption,
                                       const QList<SageSalesTooltipRow>& rows)
{
    m_title = title;
    m_caption = caption;
    m_rows = rows;
    resize(sizeHint());
    update();
}

QSize SageSalesChartTooltip::sizeHint() const
{
    const int frame = SAGE_BORDER_THICKNESS + SAGE_CHART_TOOLTIP_PADDING;
    const int rowsHeight = static_cast<int>(m_rows.size()) * SAGE_CHART_TOOLTIP_ROW_HEIGHT;
    const int height = frame + SAGE_CHART_TOOLTIP_TITLE_HEIGHT + SAGE_CHART_TOOLTIP_DIVIDER_GAP +
                       SAGE_LIST_GRID_THICKNESS + SAGE_CHART_TOOLTIP_DIVIDER_GAP + rowsHeight + frame;
    return {frame + contentWidth() + frame, height};
}

void SageSalesChartTooltip::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    const QBrush face(SAGE_COLOR_PANEL);
    qDrawPlainRect(&painter, rect(), SAGE_COLOR_CHART_TOOLTIP_BORDER, SAGE_BORDER_THICKNESS, &face);

    const int left = SAGE_BORDER_THICKNESS + SAGE_CHART_TOOLTIP_PADDING;
    const int width = contentWidth();
    int top = SAGE_BORDER_THICKNESS + SAGE_CHART_TOOLTIP_PADDING;
    drawTitleRow(painter, QRect(left, top, width, SAGE_CHART_TOOLTIP_TITLE_HEIGHT));
    top += SAGE_CHART_TOOLTIP_TITLE_HEIGHT + SAGE_CHART_TOOLTIP_DIVIDER_GAP;
    painter.fillRect(QRect(left, top, width, SAGE_LIST_GRID_THICKNESS), SAGE_COLOR_LIST_GRID);
    top += SAGE_LIST_GRID_THICKNESS + SAGE_CHART_TOOLTIP_DIVIDER_GAP;
    for (const SageSalesTooltipRow& row : std::as_const(m_rows)) {
        drawMallRow(painter, QRect(left, top, width, SAGE_CHART_TOOLTIP_ROW_HEIGHT), row);
        top += SAGE_CHART_TOOLTIP_ROW_HEIGHT;
    }
}

int SageSalesChartTooltip::contentWidth() const
{
    const QFontMetrics titleMetrics(SageFontCatalog::font(SageFontRole::ListStrong));
    const QFontMetrics captionMetrics(SageFontCatalog::font(SageFontRole::Caption));
    const QFontMetrics nameMetrics(SageFontCatalog::font(SageFontRole::List));
    int width = SAGE_CHART_TOOLTIP_WIDTH - SAGE_BORDER_THICKNESS - SAGE_CHART_TOOLTIP_PADDING -
                SAGE_CHART_TOOLTIP_PADDING - SAGE_BORDER_THICKNESS;
    width = std::max(width, titleMetrics.horizontalAdvance(m_title) + SAGE_CHART_TOOLTIP_ITEM_GAP +
                                captionMetrics.horizontalAdvance(m_caption));
    for (const SageSalesTooltipRow& row : m_rows) {
        const QFontMetrics valueMetrics(
            SageFontCatalog::font(row.m_isValueStrong ? SageFontRole::ListStrong : SageFontRole::List));
        width = std::max(width, SAGE_MALL_MARKER_BOX_SIZE + SAGE_CHART_TOOLTIP_ITEM_GAP +
                                    nameMetrics.horizontalAdvance(row.m_name) + SAGE_CHART_TOOLTIP_ITEM_GAP +
                                    valueMetrics.horizontalAdvance(row.m_value));
    }
    return width;
}

void SageSalesChartTooltip::drawTitleRow(QPainter& painter, const QRect& rowRect) const
{
    painter.setFont(SageFontCatalog::font(SageFontRole::Caption));
    painter.setPen(SAGE_COLOR_SECONDARY_TEXT);
    painter.drawText(rowRect, Qt::AlignRight | Qt::AlignVCenter, m_caption);
    painter.setFont(SageFontCatalog::font(SageFontRole::ListStrong));
    painter.setPen(SAGE_COLOR_TEXT);
    painter.drawText(rowRect, Qt::AlignLeft | Qt::AlignVCenter, m_title);
}

void SageSalesChartTooltip::drawMallRow(QPainter& painter, const QRect& rowRect, const SageSalesTooltipRow& row)
{
    const QPointF markerCenter(rowRect.left() + static_cast<double>(SAGE_MALL_MARKER_BOX_SIZE) / SAGE_CENTER_DIVISOR,
                               rowRect.top() + static_cast<double>(rowRect.height()) / SAGE_CENTER_DIVISOR);
    SageSeriesMarker::paint(painter, row.m_mall, markerCenter, SAGE_CHART_MARKER_SIZE, row.m_markerColor);

    painter.setFont(SageFontCatalog::font(row.m_isValueStrong ? SageFontRole::ListStrong : SageFontRole::List));
    painter.setPen(row.m_valueColor);
    painter.drawText(rowRect, Qt::AlignRight | Qt::AlignVCenter, row.m_value);

    const int nameLeft = rowRect.left() + SAGE_MALL_MARKER_BOX_SIZE + SAGE_CHART_TOOLTIP_ITEM_GAP;
    painter.setFont(SageFontCatalog::font(SageFontRole::List));
    painter.setPen(row.m_nameColor);
    painter.drawText(QRect(nameLeft, rowRect.top(), rowRect.left() + rowRect.width() - nameLeft, rowRect.height()),
                     Qt::AlignLeft | Qt::AlignVCenter, row.m_name);
}
