#include "ui/widgets/SageSalesKpiStrip.h"

#include "SageDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageMallStateStyle.h"
#include "ui/style/SageSeriesMarker.h"
#include "ui/widgets/SageBadge.h"

#include <QBrush>
#include <QEvent>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QHelpEvent>
#include <QPainter>
#include <QPointF>
#include <QToolTip>
#include <QVBoxLayout>
#include <qdrawutil.h>

namespace {
constexpr int SAGE_KPI_MALL_CELL_OFFSET = 1;
}

SageSalesKpiStrip::SageSalesKpiStrip(QWidget* parent)
    : QWidget(parent)
{
    setFixedHeight(SAGE_KPI_STRIP_HEIGHT);
    createWidgets();
    createLayout();
}

const QList<SageSalesKpiCell>& SageSalesKpiStrip::cells() const
{
    return m_cells;
}

int SageSalesKpiStrip::valuePixelSize(int cellIndex) const
{
    return valueFont(cellIndex).pixelSize();
}

int SageSalesKpiStrip::labelWidth(int cellIndex) const
{
    if (!hasDrawnCell(cellIndex)) {
        return SAGE_NO_MARGIN;
    }
    return labelTextWidth(m_cells.at(cellIndex), QFontMetrics(SageFontCatalog::font(SageFontRole::Caption)),
                          contentRect(cellIndex).width());
}

QString SageSalesKpiStrip::displayedLabel(int cellIndex) const
{
    if (!hasDrawnCell(cellIndex)) {
        return QString();
    }
    return fittedLabel(m_cells.at(cellIndex), QFontMetrics(SageFontCatalog::font(SageFontRole::Caption)),
                       labelWidth(cellIndex));
}

void SageSalesKpiStrip::setPeriodRange(const SageSalesPeriodRange& range)
{
    m_range = range;
    rebuildCells();
}

void SageSalesKpiStrip::setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses)
{
    m_summary = summary;
    m_statuses = statuses;
    rebuildCells();
}

QString SageSalesKpiStrip::toolTipAt(const QPoint& position) const
{
    const int cellIndex = subRowCellIndexAt(position);
    if (cellIndex == SAGE_INDEX_NONE || m_cells.at(cellIndex).m_subToolTip.isEmpty()) {
        return QString();
    }
    const SageSalesKpiCell& cell = m_cells.at(cellIndex);
    const int subWidth = deltaRowRect(contentRect(cellIndex)).width();
    const QFontMetrics subMetrics(SageFontCatalog::font(SageFontRole::Caption));
    if (subMetrics.elidedText(cell.m_sub, Qt::ElideRight, subWidth) == cell.m_sub) {
        return QString();
    }
    return SAGE_TOOL_TIP_PLAIN_TEXT_FORMAT.arg(cell.m_subToolTip.toHtmlEscaped());
}

bool SageSalesKpiStrip::event(QEvent* event)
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
    const int cellIndex = subRowCellIndexAt(helpEvent->pos());
    QToolTip::showText(helpEvent->globalPos(), toolTip, this, deltaRowRect(contentRect(cellIndex)));
    return true;
}

void SageSalesKpiStrip::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    const QBrush face(SAGE_COLOR_PANEL);
    qDrawPlainRect(&painter, rect(), SAGE_COLOR_BORDER, SAGE_BORDER_THICKNESS, &face);
    for (int cellIndex = SAGE_FIRST_INDEX; cellIndex < m_cellLayouts.size(); ++cellIndex) {
        drawCell(painter, cellIndex);
    }
}

void SageSalesKpiStrip::createWidgets()
{
    for (int mallIndex = SAGE_FIRST_INDEX; mallIndex < SAGE_MALLS.size(); ++mallIndex) {
        SageBadge* badge = new SageBadge(SageBadge::SageBadgeVariant::Loading, this);
        badge->hide();
        m_badges.append(badge);
    }
}

void SageSalesKpiStrip::createLayout()
{
    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS,
                                 SAGE_BORDER_THICKNESS);
    m_layout->setSpacing(SAGE_NO_MARGIN);
    const int cellCount = static_cast<int>(SAGE_MALLS.size()) + SAGE_KPI_MALL_CELL_OFFSET;
    const int badgeTop = SAGE_KPI_CELL_PAD_Y + SAGE_KPI_CAPTION_LINE_HEIGHT + SAGE_KPI_LINE_GAP +
                         SAGE_KPI_VALUE_TOP_OFFSET + (SAGE_KPI_LINE_HEIGHT - SAGE_BADGE_HEIGHT) / SAGE_CENTER_DIVISOR;
    for (int cellIndex = SAGE_FIRST_INDEX; cellIndex < cellCount; ++cellIndex) {
        QVBoxLayout* cellLayout = new QVBoxLayout();
        m_layout->addLayout(cellLayout, SAGE_LAYOUT_STRETCH);
        cellLayout->setContentsMargins(SAGE_KPI_CELL_PAD_X + dividerWidth(cellIndex), badgeTop, SAGE_KPI_CELL_PAD_X,
                                       SAGE_NO_MARGIN);
        cellLayout->setSpacing(SAGE_NO_MARGIN);
        if (cellIndex != SAGE_FIRST_INDEX) {
            cellLayout->addWidget(m_badges.at(cellIndex - SAGE_KPI_MALL_CELL_OFFSET), SAGE_LAYOUT_NO_STRETCH,
                                  Qt::AlignLeft | Qt::AlignTop);
        }
        cellLayout->addStretch();
        m_cellLayouts.append(cellLayout);
    }
}

void SageSalesKpiStrip::rebuildCells()
{
    if (!m_summary.has_value()) {
        return;
    }
    const SageMallSalesBoard board(*m_summary, m_statuses);
    m_cells.clear();
    m_cells.append(totalCell(*m_summary, board));
    for (const SageMallSalesBoardRow& row : board.mallRows()) {
        m_cells.append(mallCell(*m_summary, row));
    }
    syncBadges();
    update();
}

void SageSalesKpiStrip::syncBadges()
{
    for (int mallIndex = SAGE_FIRST_INDEX; mallIndex < m_badges.size(); ++mallIndex) {
        const SageSalesKpiCell& cell = m_cells.at(mallIndex + SAGE_KPI_MALL_CELL_OFFSET);
        SageBadge* badge = m_badges.at(mallIndex);
        badge->setVariant(SageMallStateStyle::badgeVariant(cell.m_badgeState));
        badge->setText(cell.m_badgeLabel);
        badge->setVisible(cell.m_hasBadge);
    }
}

SageSalesKpiCell SageSalesKpiStrip::totalCell(const SageSalesSummary& summary, const SageMallSalesBoard& board) const
{
    const SageSalesMetric metric = summary.metric();
    const int dataMallCount = board.dataMallCount();
    SageSalesKpiCell cell;
    cell.m_labelForms = SageSalesFormatter::totalLabelForms(metric, board);
    cell.m_label = cell.m_labelForms.constFirst();
    if (dataMallCount == SAGE_SALES_MALL_COUNT_NONE) {
        cell.m_value = SAGE_UI_AMOUNT_EMPTY_MARK;
        cell.m_valueColor = SAGE_COLOR_TEXT_PLACEHOLDER;
        const int loadingMallCount = board.loadingMallCount();
        cell.m_sub = loadingMallCount > SAGE_SALES_MALL_COUNT_NONE
                         ? SAGE_UI_SALES_LOADING_COUNT_FORMAT.arg(loadingMallCount)
                         : SAGE_UI_SALES_NO_NORMAL_MALL;
        return cell;
    }
    const bool isRefreshing = board.isRefreshing();
    cell.m_value = SageSalesFormatter::formatNumber(metric, summary.total());
    cell.m_valueColor = isRefreshing ? SAGE_COLOR_SECONDARY_TEXT : SAGE_COLOR_TEXT;
    cell.m_unit = SageSalesFormatter::unitLabel(SageSalesFormatter::metricUnit(metric));
    cell.m_delta = SageSalesFormatter::formatSummaryDelta(summary, summary.totalChange());
    cell.m_deltaColor = isRefreshing ? SAGE_COLOR_SECONDARY_TEXT : deltaColor(summary, summary.totalChange());
    cell.m_sub = isRefreshing ? SAGE_UI_SALES_REFRESHING : SageSalesFormatter::comparisonLabel(metric, m_range);
    return cell;
}

SageSalesKpiCell SageSalesKpiStrip::mallCell(const SageSalesSummary& summary, const SageMallSalesBoardRow& row) const
{
    const SageSalesMetric metric = summary.metric();
    const SageMall mall = row.m_status.m_mall;
    const bool isRefreshing = row.m_status.m_state == SageMallSalesState::Refreshing;
    SageSalesKpiCell cell;
    cell.m_label = SageSalesFormatter::mallShortName(mall);
    cell.m_hasMarker = true;
    cell.m_mall = mall;
    if (!row.m_hasData) {
        cell.m_markerColor = SAGE_COLOR_SERIES_INACTIVE;
        cell.m_hasBadge = true;
        cell.m_badgeState = row.m_status.m_state;
        cell.m_badgeLabel = SageSalesFormatter::mallStateLabel(row.m_status);
        cell.m_sub = SageSalesFormatter::mallStateCause(row.m_status, m_range);
        cell.m_subToolTip = SageSalesFormatter::mallErrorCause(row.m_status);
        return cell;
    }
    cell.m_markerColor = isRefreshing ? SAGE_COLOR_SERIES_REFRESHING : SageSeriesMarker::seriesColor(mall);
    cell.m_tag = isRefreshing ? SAGE_UI_SALES_REFRESHING : QString();
    cell.m_value = SageSalesFormatter::formatNumber(metric, row.m_entry.m_value);
    cell.m_valueColor = isRefreshing ? SAGE_COLOR_SECONDARY_TEXT : SAGE_COLOR_TEXT;
    cell.m_unit = SageSalesFormatter::unitLabel(SageSalesFormatter::metricUnit(metric));
    cell.m_delta = SageSalesFormatter::formatSummaryDelta(summary, row.m_entry.m_change);
    cell.m_deltaColor = isRefreshing ? SAGE_COLOR_SECONDARY_TEXT : deltaColor(summary, row.m_entry.m_change);
    cell.m_sub =
        SageSalesSummary::isAdditiveMetric(metric)
            ? SAGE_UI_SALES_SHARE_FORMAT.arg(SageSalesFormatter::formatSharePercent(row.m_entry.m_sharePercent))
            : SAGE_UI_SALES_DIFFERENCE_FORMAT.arg(
                  SageSalesFormatter::formatDifference(metric, row.m_entry.m_differenceFromTotal));
    return cell;
}

QColor SageSalesKpiStrip::deltaColor(const SageSalesSummary& summary, double change)
{
    const SageSalesDeltaDirection direction = SageSalesFormatter::summaryDeltaDirection(summary, change);
    if (direction == SageSalesDeltaDirection::NotCompared) {
        return SAGE_COLOR_SECONDARY_TEXT;
    }
    return direction == SageSalesDeltaDirection::Down ? SAGE_COLOR_ERROR : SAGE_COLOR_TEXT;
}

int SageSalesKpiStrip::dividerWidth(int cellIndex)
{
    return cellIndex == SAGE_FIRST_INDEX ? SAGE_NO_MARGIN : SAGE_BORDER_THICKNESS;
}

bool SageSalesKpiStrip::hasDrawnCell(int cellIndex) const
{
    return cellIndex >= SAGE_FIRST_INDEX && cellIndex < m_cells.size() && cellIndex < m_cellLayouts.size();
}

QRect SageSalesKpiStrip::contentRect(int cellIndex) const
{
    const QRect cellRect = m_cellLayouts.at(cellIndex)->geometry();
    return cellRect.adjusted(SAGE_KPI_CELL_PAD_X + dividerWidth(cellIndex), SAGE_KPI_CELL_PAD_Y, -SAGE_KPI_CELL_PAD_X,
                             -SAGE_KPI_CELL_PAD_Y);
}

QRect SageSalesKpiStrip::valueRowRect(const QRect& content)
{
    return {content.left(),
            content.top() + SAGE_KPI_CAPTION_LINE_HEIGHT + SAGE_KPI_LINE_GAP + SAGE_KPI_VALUE_TOP_OFFSET,
            content.width(), SAGE_KPI_LINE_HEIGHT};
}

QRect SageSalesKpiStrip::deltaRowRect(const QRect& content)
{
    const QRect valueRow = valueRowRect(content);
    return {content.left(), valueRow.top() + SAGE_KPI_LINE_HEIGHT + SAGE_KPI_LINE_GAP, content.width(),
            SAGE_KPI_CAPTION_LINE_HEIGHT};
}

int SageSalesKpiStrip::subRowCellIndexAt(const QPoint& position) const
{
    for (int cellIndex = SAGE_FIRST_INDEX; cellIndex < m_cells.size(); ++cellIndex) {
        if (hasDrawnCell(cellIndex) && deltaRowRect(contentRect(cellIndex)).contains(position)) {
            return cellIndex;
        }
    }
    return SAGE_INDEX_NONE;
}

QFont SageSalesKpiStrip::valueFont(int cellIndex) const
{
    const QFont kpiFont = SageFontCatalog::font(SageFontRole::Kpi);
    if (!hasDrawnCell(cellIndex)) {
        return kpiFont;
    }
    const SageSalesKpiCell& cell = m_cells.at(cellIndex);
    int availableWidth = contentRect(cellIndex).width();
    if (!cell.m_unit.isEmpty()) {
        availableWidth -= QFontMetrics(SageFontCatalog::font(SageFontRole::Caption)).horizontalAdvance(cell.m_unit) +
                          SAGE_KPI_UNIT_GAP;
    }
    if (QFontMetrics(kpiFont).horizontalAdvance(cell.m_value) <= availableWidth) {
        return kpiFont;
    }
    return SageFontCatalog::font(SageFontRole::Summary);
}

void SageSalesKpiStrip::drawCell(QPainter& painter, int cellIndex) const
{
    const QRect cellRect = m_cellLayouts.at(cellIndex)->geometry();
    if (cellIndex == SAGE_FIRST_INDEX) {
        painter.fillRect(cellRect, SAGE_COLOR_ACCENT_SURFACE);
    } else {
        painter.fillRect(QRect(cellRect.left(), cellRect.top(), SAGE_BORDER_THICKNESS, cellRect.height()),
                         SAGE_COLOR_LIST_GRID);
    }
    if (cellIndex >= m_cells.size()) {
        return;
    }
    const SageSalesKpiCell& cell = m_cells.at(cellIndex);
    const QRect content = contentRect(cellIndex);
    const QRect labelRow(content.left(), content.top(), content.width(), SAGE_KPI_CAPTION_LINE_HEIGHT);
    const QRect valueRow = valueRowRect(content);
    const QRect deltaRow = deltaRowRect(content);
    drawLabelRow(painter, labelRow, cell);
    if (!cell.m_hasBadge) {
        drawValueRow(painter, valueRow, cellIndex);
    }
    drawDeltaRow(painter, deltaRow, cell);
}

int SageSalesKpiStrip::labelTextWidth(const SageSalesKpiCell& cell, const QFontMetrics& metrics, int rowWidth)
{
    const int markerWidth = cell.m_hasMarker ? SAGE_MALL_MARKER_BOX_SIZE + SAGE_KPI_ITEM_GAP : SAGE_NO_MARGIN;
    const int tagWidth =
        cell.m_tag.isEmpty() ? SAGE_NO_MARGIN : metrics.horizontalAdvance(cell.m_tag) + SAGE_KPI_ITEM_GAP;
    return rowWidth - markerWidth - tagWidth;
}

QString SageSalesKpiStrip::fittedLabel(const SageSalesKpiCell& cell, const QFontMetrics& metrics, int width)
{
    QString label = cell.m_label;
    for (const QString& form : cell.m_labelForms) {
        label = form;
        if (metrics.horizontalAdvance(form) <= width) {
            return form;
        }
    }
    return metrics.elidedText(label, Qt::ElideRight, width);
}

void SageSalesKpiStrip::drawLabelRow(QPainter& painter, const QRect& row, const SageSalesKpiCell& cell)
{
    const QFont font = SageFontCatalog::font(SageFontRole::Caption);
    const QFontMetrics metrics(font);
    int textLeft = row.left();
    if (cell.m_hasMarker) {
        const QPointF center(row.left() + static_cast<double>(SAGE_MALL_MARKER_BOX_SIZE) / SAGE_CENTER_DIVISOR,
                             row.top() + static_cast<double>(row.height()) / SAGE_CENTER_DIVISOR);
        SageSeriesMarker::paint(painter, cell.m_mall, center, SAGE_CHART_MARKER_SIZE, cell.m_markerColor);
        textLeft += SAGE_MALL_MARKER_BOX_SIZE + SAGE_KPI_ITEM_GAP;
    }
    const int textWidth = labelTextWidth(cell, metrics, row.width());
    const QString label = fittedLabel(cell, metrics, textWidth);
    painter.setFont(font);
    painter.setPen(SAGE_COLOR_TEXT_MUTED);
    painter.drawText(QRect(textLeft, row.top(), textWidth, row.height()), Qt::AlignLeft | Qt::AlignVCenter, label);
    if (cell.m_tag.isEmpty()) {
        return;
    }
    const int tagLeft = textLeft + metrics.horizontalAdvance(label) + SAGE_KPI_ITEM_GAP;
    painter.setPen(SAGE_COLOR_PRIMARY);
    painter.drawText(QRect(tagLeft, row.top(), metrics.horizontalAdvance(cell.m_tag), row.height()),
                     Qt::AlignLeft | Qt::AlignVCenter, cell.m_tag);
}

void SageSalesKpiStrip::drawValueRow(QPainter& painter, const QRect& row, int cellIndex) const
{
    const SageSalesKpiCell& cell = m_cells.at(cellIndex);
    const QFont font = valueFont(cellIndex);
    const QFontMetrics metrics(font);
    const int baseline = row.top() + (row.height() - metrics.height()) / SAGE_CENTER_DIVISOR + metrics.ascent();
    painter.setFont(font);
    painter.setPen(cell.m_valueColor);
    painter.drawText(QPointF(row.left(), baseline), cell.m_value);
    if (cell.m_unit.isEmpty()) {
        return;
    }
    painter.setFont(SageFontCatalog::font(SageFontRole::Caption));
    painter.setPen(SAGE_COLOR_SECONDARY_TEXT);
    painter.drawText(QPointF(row.left() + metrics.horizontalAdvance(cell.m_value) + SAGE_KPI_UNIT_GAP, baseline),
                     cell.m_unit);
}

void SageSalesKpiStrip::drawDeltaRow(QPainter& painter, const QRect& row, const SageSalesKpiCell& cell)
{
    int subLeft = row.left();
    if (!cell.m_delta.isEmpty()) {
        const QFont deltaFont = SageFontCatalog::font(SageFontRole::CaptionStrong);
        const int deltaWidth = QFontMetrics(deltaFont).horizontalAdvance(cell.m_delta);
        painter.setFont(deltaFont);
        painter.setPen(cell.m_deltaColor);
        painter.drawText(QRect(subLeft, row.top(), deltaWidth, row.height()), Qt::AlignLeft | Qt::AlignVCenter,
                         cell.m_delta);
        subLeft += deltaWidth + SAGE_KPI_ITEM_GAP;
    }
    const QFont subFont = SageFontCatalog::font(SageFontRole::Caption);
    const int subWidth = row.left() + row.width() - subLeft;
    painter.setFont(subFont);
    painter.setPen(SAGE_COLOR_SECONDARY_TEXT);
    painter.drawText(QRect(subLeft, row.top(), subWidth, row.height()), Qt::AlignLeft | Qt::AlignVCenter,
                     QFontMetrics(subFont).elidedText(cell.m_sub, Qt::ElideRight, subWidth));
}
