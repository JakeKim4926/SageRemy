#include "ui/widgets/SageSalesTrendChart.h"

#include "core/dashboard/SageMallSalesBoard.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageSeriesMarker.h"

#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QHideEvent>
#include <QLineF>
#include <QMouseEvent>
#include <QMoveEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QRegion>
#include <QResizeEvent>
#include <QSize>
#include <QSizePolicy>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

SageSalesTrendChart::SageSalesTrendChart(QWidget* parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
}

int SageSalesTrendChart::binCount() const
{
    qsizetype count = SAGE_SALES_BIN_COUNT_NONE;
    for (const SageSalesTrendSeries& series : m_series) {
        count = std::max(count, series.m_values.size());
    }
    return static_cast<int>(count);
}

QRect SageSalesTrendChart::plotRect() const
{
    const int left = plotLeft();
    return {left, SAGE_CHART_TOP_PAD, plotRight() - left, plotBottom() - SAGE_CHART_TOP_PAD};
}

QList<SageSalesTrendYTick> SageSalesTrendChart::yTicks() const
{
    QList<SageSalesTrendYTick> ticks;
    for (int tickIndex = SAGE_FIRST_INDEX; tickIndex < m_yTickValues.size(); ++tickIndex) {
        SageSalesTrendYTick tick;
        tick.m_value = m_yTickValues.at(tickIndex);
        tick.m_label = m_yTickLabels.at(tickIndex);
        tick.m_y = static_cast<int>(SageSalesFormatter::roundHalfUp(valueY(tick.m_value)));
        ticks.append(tick);
    }
    return ticks;
}

QList<SageSalesTrendXTick> SageSalesTrendChart::xTicks() const
{
    const int count = binCount();
    if (count == SAGE_SALES_BIN_COUNT_NONE) {
        return {};
    }
    const int interval = xTickInterval(count);
    QList<int> binIndexes;
    for (int binIndex = SAGE_FIRST_INDEX; binIndex < count; binIndex += interval) {
        binIndexes.append(binIndex);
    }
    const int lastIndex = count - SAGE_LAST_INDEX_OFFSET;
    if (binIndexes.last() != lastIndex) {
        const double remaining = lastIndex - binIndexes.last();
        if (remaining >= static_cast<double>(interval) / SAGE_CENTER_DIVISOR) {
            binIndexes.append(lastIndex);
        } else {
            binIndexes.last() = lastIndex;
        }
    }

    QList<SageSalesTrendXTick> ticks;
    for (const int binIndex : std::as_const(binIndexes)) {
        SageSalesTrendXTick tick;
        tick.m_binIndex = binIndex;
        tick.m_label = SageSalesFormatter::binAxisLabel(m_range, binIndex);
        tick.m_x = static_cast<int>(SageSalesFormatter::roundHalfUp(binX(binIndex)));
        ticks.append(tick);
    }
    return ticks;
}

double SageSalesTrendChart::binX(int binIndex) const
{
    const double left = plotLeft();
    const double right = plotRight();
    const int count = binCount();
    if (count <= SAGE_SALES_CHART_SINGLE_POINT_COUNT) {
        return (left + right) / SAGE_CENTER_DIVISOR;
    }
    const double ratio = static_cast<double>(binIndex) / (count - SAGE_LAST_INDEX_OFFSET);
    return left + ratio * (right - left);
}

QList<QPointF> SageSalesTrendChart::seriesPoints(SageMall mall) const
{
    for (const SageSalesTrendSeries& series : m_series) {
        if (series.m_mall == mall) {
            return pointsOf(series);
        }
    }
    return {};
}

bool SageSalesTrendChart::hasAllMarkers() const
{
    return binCount() <= SAGE_SALES_CHART_ALL_MARKERS_MAX_POINTS;
}

QList<SageSalesTrendLabel> SageSalesTrendChart::seriesLabels() const
{
    QList<SageSalesTrendLabel> labels;
    for (const SageSalesTrendSeries& series : m_series) {
        const QList<QPointF> points = pointsOf(series);
        if (points.isEmpty()) {
            continue;
        }
        SageSalesTrendLabel label;
        label.m_mall = series.m_mall;
        label.m_text = seriesLabelText(series);
        label.m_textColor = series.m_isRefreshing ? SAGE_COLOR_SECONDARY_TEXT : SAGE_COLOR_TEXT;
        label.m_lineColor = lineColor(series);
        label.m_end = points.last();
        label.m_center = label.m_end.y();
        labels.append(label);
    }
    if (labels.isEmpty()) {
        return labels;
    }

    QList<int> order;
    for (int labelIndex = SAGE_FIRST_INDEX; labelIndex < labels.size(); ++labelIndex) {
        order.append(labelIndex);
    }
    std::stable_sort(order.begin(), order.end(),
                     [&labels](int left, int right) { return labels.at(left).m_end.y() < labels.at(right).m_end.y(); });
    for (int orderIndex = SAGE_FIRST_INDEX + SAGE_LAST_INDEX_OFFSET; orderIndex < order.size(); ++orderIndex) {
        const double previousCenter = labels.at(order.at(orderIndex - SAGE_LAST_INDEX_OFFSET)).m_center;
        SageSalesTrendLabel& label = labels[order.at(orderIndex)];
        if (label.m_center - previousCenter < SAGE_CHART_LABEL_MIN_GAP) {
            label.m_center = previousCenter + SAGE_CHART_LABEL_MIN_GAP;
        }
    }
    const double overflow = labels.at(order.last()).m_center - plotBottom();
    if (overflow > SAGE_SALES_EMPTY_VALUE) {
        for (SageSalesTrendLabel& label : labels) {
            label.m_center -= overflow;
        }
    }
    return labels;
}

QRectF SageSalesTrendChart::labelRect(const SageSalesTrendLabel& label) const
{
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    const double halfLine = static_cast<double>(SAGE_CHART_TEXT_LINE_HEIGHT) / SAGE_CENTER_DIVISOR;
    return {label.m_end.x() + SAGE_CHART_LABEL_OFFSET, SageSalesFormatter::roundHalfUp(label.m_center - halfLine),
            static_cast<double>(metrics.horizontalAdvance(label.m_text)),
            static_cast<double>(SAGE_CHART_TEXT_LINE_HEIGHT)};
}

bool SageSalesTrendChart::isEmptyState() const
{
    return m_series.isEmpty();
}

QString SageSalesTrendChart::emptyTitle() const
{
    if (m_range.isEmpty()) {
        return SAGE_UI_PERIOD_EMPTY_RANGE;
    }
    return hasEmptyProgress() ? SAGE_UI_SALES_CHART_LOADING_TITLE : SAGE_UI_SALES_CHART_EMPTY_TITLE;
}

QString SageSalesTrendChart::emptyBody() const
{
    if (m_range.isEmpty()) {
        return SageSalesFormatter::emptyRangeChartBody(m_range);
    }
    if (hasEmptyProgress()) {
        return SAGE_UI_SALES_CHART_PROGRESS_FORMAT.arg(m_doneCount).arg(m_linkedCount);
    }
    return SAGE_UI_SALES_CHART_EMPTY_BODY;
}

bool SageSalesTrendChart::hasEmptyProgress() const
{
    return m_loadingCount > SAGE_SALES_MALL_COUNT_NONE;
}

int SageSalesTrendChart::emptyProgressPercent() const
{
    const double doneRatio = m_linkedCount > SAGE_SALES_MALL_COUNT_NONE
                                 ? static_cast<double>(m_doneCount) / m_linkedCount
                                 : SAGE_SALES_EMPTY_VALUE;
    return static_cast<int>(SageSalesFormatter::roundHalfUp(doneRatio * SAGE_PERCENT_SCALE));
}

int SageSalesTrendChart::hoverIndex() const
{
    return m_hoverIndex;
}

const SageSalesChartTooltip* SageSalesTrendChart::findTooltip() const
{
    return m_tooltip.data();
}

qint64 SageSalesTrendChart::gridLayerCacheKey() const
{
    return m_gridLayer.cacheKey();
}

qint64 SageSalesTrendChart::seriesLayerCacheKey() const
{
    return m_seriesLayer.cacheKey();
}

void SageSalesTrendChart::setPeriodRange(const SageSalesPeriodRange& range)
{
    m_range = range;
    m_hasValidPaintCache = false;
    syncTooltip();
    update();
}

void SageSalesTrendChart::setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses)
{
    m_metric = summary.metric();
    m_totalSeries = summary.totalSeries();
    m_series.clear();
    m_noDataStatuses.clear();
    m_loadingCount = SAGE_SALES_MALL_COUNT_NONE;
    m_linkedCount = SAGE_SALES_MALL_COUNT_NONE;
    int pendingCount = SAGE_SALES_MALL_COUNT_NONE;

    const SageMallSalesBoard board(summary, statuses);
    for (const SageMallSalesBoardRow& row : board.mallRows()) {
        const SageMallSalesState state = row.m_status.m_state;
        if (row.m_hasData) {
            SageSalesTrendSeries series;
            series.m_mall = row.m_status.m_mall;
            series.m_isRefreshing = state == SageMallSalesState::Refreshing;
            series.m_values = row.m_entry.m_series;
            m_series.append(series);
        } else {
            m_noDataStatuses.append(row.m_status);
        }
        if (state == SageMallSalesState::Loading) {
            ++m_loadingCount;
        }
        if (state != SageMallSalesState::Unlinked) {
            ++m_linkedCount;
        }
        if (state == SageMallSalesState::Loading || state == SageMallSalesState::Refreshing) {
            ++pendingCount;
        }
    }
    m_doneCount = m_linkedCount - pendingCount;
    rebuildAxis();
    m_hasValidPaintCache = false;
    if (m_hoverIndex >= binCount()) {
        m_hoverIndex = SAGE_INDEX_NONE;
    }
    syncTooltip();
    update();
}

void SageSalesTrendChart::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    if (isEmptyState()) {
        QPainter painter(this);
        drawEmptyState(painter);
        return;
    }
    if (!hasCurrentPaintCache()) {
        rebuildPaintCache();
    }
    QPainter painter(this);
    painter.drawPixmap(QPoint(), m_gridLayer);
    drawGuide(painter);
    painter.drawPixmap(QPoint(), m_seriesLayer);
    drawHoverMarkers(painter);
    drawAxisLabels(painter);
    drawSeriesLabels(painter);
}

bool SageSalesTrendChart::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::Move) {
        syncTooltip();
    }
    return QWidget::eventFilter(watched, event);
}

void SageSalesTrendChart::mouseMoveEvent(QMouseEvent* event)
{
    if (!isEmptyState()) {
        setHoverIndex(hoverBinAt(event->position().x()));
    }
    QWidget::mouseMoveEvent(event);
}

void SageSalesTrendChart::leaveEvent(QEvent* event)
{
    setHoverIndex(SAGE_INDEX_NONE);
    QWidget::leaveEvent(event);
}

void SageSalesTrendChart::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    m_hasValidPaintCache = false;
    syncTooltip();
}

void SageSalesTrendChart::moveEvent(QMoveEvent* event)
{
    QWidget::moveEvent(event);
    syncTooltip();
}

void SageSalesTrendChart::hideEvent(QHideEvent* event)
{
    setHoverIndex(SAGE_INDEX_NONE);
    QWidget::hideEvent(event);
}

void SageSalesTrendChart::rebuildAxis()
{
    m_yTickValues.clear();
    m_yTickLabels.clear();
    m_axisTop = SAGE_SALES_EMPTY_VALUE;
    bool hasValue = false;
    double maxValue = SAGE_SALES_EMPTY_VALUE;
    for (const SageSalesTrendSeries& series : std::as_const(m_series)) {
        for (const double value : series.m_values) {
            maxValue = hasValue ? std::max(maxValue, value) : value;
            hasValue = true;
        }
    }
    if (!hasValue) {
        return;
    }

    const double paddedMax = maxValue * SAGE_SALES_CHART_HEADROOM_RATIO;
    const SageSalesAxisStep step = SageSalesFormatter::niceAxisStep(paddedMax / SAGE_SALES_CHART_Y_TICK_INTERVALS);
    m_axisTop = std::ceil(paddedMax / step.m_value) * step.m_value;
    for (double tick = SAGE_SALES_EMPTY_VALUE; tick <= m_axisTop + SAGE_SALES_CHART_TICK_TOLERANCE;
         tick += step.m_value) {
        m_yTickValues.append(tick);
        m_yTickLabels.append(SageSalesFormatter::formatAxisTick(m_metric, tick, step.m_decimals));
    }
}

bool SageSalesTrendChart::hasCurrentPaintCache() const
{
    return m_hasValidPaintCache && m_gridLayer.devicePixelRatio() == devicePixelRatioF();
}

void SageSalesTrendChart::rebuildPaintCache()
{
    m_cachedYTicks = yTicks();
    m_cachedXTicks = xTicks();
    m_cachedSeriesLabels = seriesLabels();
    m_gridLayer = transparentLayer();
    m_seriesLayer = transparentLayer();
    QPainter gridPainter(&m_gridLayer);
    drawGrid(gridPainter);
    QPainter seriesPainter(&m_seriesLayer);
    drawSeries(seriesPainter);
    m_hasValidPaintCache = true;
}

QPixmap SageSalesTrendChart::transparentLayer() const
{
    const qreal ratio = devicePixelRatioF();
    QPixmap layer(size() * ratio);
    layer.setDevicePixelRatio(ratio);
    layer.fill(Qt::transparent);
    return layer;
}

void SageSalesTrendChart::setHoverIndex(int hoverIndex)
{
    if (hoverIndex == m_hoverIndex) {
        return;
    }
    const QRect previousBand = hoverBandRect(m_hoverIndex);
    m_hoverIndex = hoverIndex;
    syncTooltip();
    update(QRegion(previousBand).united(hoverBandRect(m_hoverIndex)));
}

void SageSalesTrendChart::syncTooltip()
{
    if (m_hoverIndex == SAGE_INDEX_NONE || isEmptyState() || !isVisible()) {
        if (!m_tooltip.isNull()) {
            m_tooltip->hide();
        }
        return;
    }

    QWidget* overlayParent = window();
    if (m_tooltip.isNull()) {
        m_tooltip = new SageSalesChartTooltip(overlayParent);
        connect(this, &QObject::destroyed, m_tooltip.data(), &QObject::deleteLater);
        watchAncestorMoves();
    } else if (m_tooltip->parentWidget() != overlayParent) {
        m_tooltip->setParent(overlayParent);
    }
    m_tooltip->setContent(SageSalesFormatter::binTitle(m_range, m_hoverIndex), tooltipCaption(), tooltipRows());
    m_tooltip->move(mapTo(overlayParent, tooltipTopLeft(m_tooltip->width())));
    m_tooltip->show();
    m_tooltip->raise();
}

void SageSalesTrendChart::watchAncestorMoves()
{
    for (QWidget* ancestor = parentWidget(); ancestor != nullptr && !ancestor->isWindow();
         ancestor = ancestor->parentWidget()) {
        ancestor->installEventFilter(this);
    }
}

QPoint SageSalesTrendChart::tooltipTopLeft(int tooltipWidth) const
{
    const int guideRight =
        static_cast<int>(SageSalesFormatter::roundHalfUp(binX(m_hoverIndex))) + SAGE_CHART_GUIDE_WIDTH;
    int left = guideRight + SAGE_CHART_TOOLTIP_OFFSET;
    if (left + tooltipWidth > width() - SAGE_CHART_TOOLTIP_EDGE_INSET) {
        left = guideRight - SAGE_CHART_TOOLTIP_OFFSET - tooltipWidth;
    }
    return {std::max(SAGE_CHART_TOOLTIP_EDGE_INSET, left), SAGE_CHART_TOP_PAD - SAGE_CHART_TOOLTIP_LIFT};
}

QList<SageSalesTooltipRow> SageSalesTrendChart::tooltipRows() const
{
    QList<SageSalesTrendSeries> dataSeries;
    for (const SageSalesTrendSeries& series : m_series) {
        if (m_hoverIndex < series.m_values.size()) {
            dataSeries.append(series);
        }
    }
    const int hoverIndex = m_hoverIndex;
    std::stable_sort(dataSeries.begin(), dataSeries.end(),
                     [hoverIndex](const SageSalesTrendSeries& left, const SageSalesTrendSeries& right) {
                         return left.m_values.at(hoverIndex) > right.m_values.at(hoverIndex);
                     });

    QList<SageSalesTooltipRow> rows;
    for (const SageSalesTrendSeries& series : std::as_const(dataSeries)) {
        SageSalesTooltipRow row;
        row.m_mall = series.m_mall;
        row.m_name = SageSalesFormatter::mallShortName(series.m_mall);
        row.m_value = SageSalesFormatter::formatValueWithUnit(m_metric, series.m_values.at(hoverIndex));
        row.m_markerColor = lineColor(series);
        row.m_nameColor = SAGE_COLOR_TEXT;
        row.m_valueColor = series.m_isRefreshing ? SAGE_COLOR_SECONDARY_TEXT : SAGE_COLOR_TEXT;
        row.m_isValueStrong = true;
        rows.append(row);
    }
    for (const SageMallSalesStatusDto& status : m_noDataStatuses) {
        SageSalesTooltipRow row;
        row.m_mall = status.m_mall;
        row.m_name = SageSalesFormatter::mallShortName(status.m_mall);
        row.m_value = SageSalesFormatter::mallStateLabel(status.m_state);
        row.m_markerColor = SAGE_COLOR_SERIES_INACTIVE;
        row.m_nameColor = SAGE_COLOR_SECONDARY_TEXT;
        row.m_valueColor = SAGE_COLOR_SECONDARY_TEXT;
        row.m_isValueStrong = false;
        rows.append(row);
    }
    return rows;
}

QString SageSalesTrendChart::tooltipCaption() const
{
    const QString totalName =
        SageSalesSummary::isAdditiveMetric(m_metric) ? SAGE_UI_SALES_TOTAL_SUM : SAGE_UI_SALES_TOTAL_OVERALL;
    const double total = m_hoverIndex < m_totalSeries.size() ? m_totalSeries.at(m_hoverIndex) : SAGE_SALES_EMPTY_VALUE;
    return SAGE_UI_SALES_TOOLTIP_TOTAL_FORMAT.arg(totalName, SageSalesFormatter::formatValueWithUnit(m_metric, total));
}

int SageSalesTrendChart::plotLeft() const
{
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    int labelWidth = SAGE_NO_MARGIN;
    for (const QString& label : m_yTickLabels) {
        labelWidth = std::max(labelWidth, metrics.horizontalAdvance(label));
    }
    return std::max(SAGE_CHART_AXIS_WIDTH, labelWidth + SAGE_CHART_AXIS_LABEL_GAP);
}

int SageSalesTrendChart::plotRight() const
{
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    int labelWidth = SAGE_NO_MARGIN;
    for (const SageSalesTrendSeries& series : m_series) {
        labelWidth = std::max(labelWidth, metrics.horizontalAdvance(seriesLabelText(series)));
    }
    return width() - std::max(SAGE_CHART_LABEL_WIDTH, SAGE_CHART_LABEL_OFFSET + labelWidth);
}

int SageSalesTrendChart::plotBottom() const
{
    return height() - SAGE_CHART_X_AXIS_HEIGHT;
}

double SageSalesTrendChart::valueY(double value) const
{
    const double bottom = plotBottom();
    if (m_axisTop <= SAGE_SALES_EMPTY_VALUE) {
        return bottom;
    }
    const double ratio = value / m_axisTop;
    return bottom - ratio * (bottom - SAGE_CHART_TOP_PAD);
}

int SageSalesTrendChart::hoverBinAt(double pointerX) const
{
    const int left = plotLeft();
    const int right = plotRight();
    if (pointerX < left - SAGE_CHART_HOVER_HIT_PAD || pointerX > right + SAGE_CHART_HOVER_HIT_PAD) {
        return SAGE_INDEX_NONE;
    }
    const int count = binCount();
    if (count <= SAGE_SALES_CHART_SINGLE_POINT_COUNT) {
        return SAGE_FIRST_INDEX;
    }
    const int lastIndex = count - SAGE_LAST_INDEX_OFFSET;
    const double ratio = (pointerX - left) / (right - left);
    const int nearest = static_cast<int>(SageSalesFormatter::roundHalfUp(ratio * lastIndex));
    return std::clamp(nearest, SAGE_FIRST_INDEX, lastIndex);
}

QList<QPointF> SageSalesTrendChart::pointsOf(const SageSalesTrendSeries& series) const
{
    QList<QPointF> points;
    for (int binIndex = SAGE_FIRST_INDEX; binIndex < series.m_values.size(); ++binIndex) {
        points.append(QPointF(binX(binIndex), valueY(series.m_values.at(binIndex))));
    }
    return points;
}

QColor SageSalesTrendChart::lineColor(const SageSalesTrendSeries& series)
{
    return series.m_isRefreshing ? SAGE_COLOR_SERIES_REFRESHING : SageSeriesMarker::seriesColor(series.m_mall);
}

QString SageSalesTrendChart::seriesLabelText(const SageSalesTrendSeries& series)
{
    const QString shortName = SageSalesFormatter::mallShortName(series.m_mall);
    return series.m_isRefreshing ? SAGE_UI_SALES_PAIR_FORMAT.arg(shortName, SAGE_UI_SALES_REFRESHING) : shortName;
}

int SageSalesTrendChart::xTickInterval(int binCount)
{
    for (std::size_t ruleIndex = SAGE_FIRST_INDEX; ruleIndex < SAGE_SALES_CHART_X_TICK_POINT_LIMITS.size();
         ++ruleIndex) {
        if (binCount <= SAGE_SALES_CHART_X_TICK_POINT_LIMITS.at(ruleIndex)) {
            return SAGE_SALES_CHART_X_TICK_INTERVALS.at(ruleIndex);
        }
    }
    return SAGE_SALES_CHART_X_TICK_WIDEST_INTERVAL;
}

QPen SageSalesTrendChart::hoverOutlinePen()
{
    return QPen(SAGE_COLOR_PANEL, SAGE_ICON_STROKE, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin);
}

QRect SageSalesTrendChart::guideRect(int hoverIndex) const
{
    const int guideLeft = static_cast<int>(SageSalesFormatter::roundHalfUp(binX(hoverIndex)));
    return {guideLeft, SAGE_CHART_TOP_PAD, SAGE_CHART_GUIDE_WIDTH, plotBottom() - SAGE_CHART_TOP_PAD};
}

QRect SageSalesTrendChart::hoverBandRect(int hoverIndex) const
{
    if (hoverIndex == SAGE_INDEX_NONE) {
        return {};
    }
    const double markerReach = SageSeriesMarker::reach(SAGE_CHART_HOVER_MARKER_SIZE, hoverOutlinePen());
    const QRectF markerBand(binX(hoverIndex) - markerReach, SAGE_NO_MARGIN, markerReach + markerReach, height());
    return markerBand.toAlignedRect().united(guideRect(hoverIndex));
}

void SageSalesTrendChart::drawGrid(QPainter& painter) const
{
    const int left = plotLeft();
    const int gridWidth = plotRight() - left;
    const int bottom = plotBottom();
    for (const SageSalesTrendYTick& tick : std::as_const(m_cachedYTicks)) {
        const QColor color = tick.m_value == SAGE_SALES_EMPTY_VALUE ? SAGE_COLOR_BORDER : SAGE_COLOR_LIST_GRID;
        painter.fillRect(QRect(left, tick.m_y, gridWidth, SAGE_CHART_GRID_THICKNESS), color);
    }
    painter.fillRect(QRect(left, bottom, gridWidth, SAGE_CHART_GRID_THICKNESS), SAGE_COLOR_BORDER);
    for (const SageSalesTrendXTick& tick : std::as_const(m_cachedXTicks)) {
        painter.fillRect(QRect(tick.m_x, bottom, SAGE_CHART_GRID_THICKNESS, SAGE_CHART_X_TICK_LENGTH),
                         SAGE_COLOR_BORDER);
    }
}

void SageSalesTrendChart::drawGuide(QPainter& painter) const
{
    if (m_hoverIndex == SAGE_INDEX_NONE) {
        return;
    }
    painter.fillRect(guideRect(m_hoverIndex), SAGE_COLOR_TEXT_MUTED);
}

void SageSalesTrendChart::drawSeries(QPainter& painter) const
{
    const bool isAllMarkers = hasAllMarkers();
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    for (int seriesIndex = SAGE_FIRST_INDEX; seriesIndex < m_series.size(); ++seriesIndex) {
        const SageSalesTrendSeries& series = m_series.at(seriesIndex);
        const QList<QPointF> points = pointsOf(series);
        if (points.isEmpty()) {
            continue;
        }
        const QColor color = lineColor(series);
        if (points.size() > SAGE_SALES_CHART_SINGLE_POINT_COUNT) {
            QPainterPath path(points.first());
            for (int pointIndex = SAGE_FIRST_INDEX + SAGE_LAST_INDEX_OFFSET; pointIndex < points.size(); ++pointIndex) {
                path.lineTo(points.at(pointIndex));
            }
            painter.setPen(SageSeriesMarker::seriesPen(series.m_mall, color));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(path);
        }
        if (isAllMarkers) {
            for (const QPointF& point : points) {
                SageSeriesMarker::paint(painter, series.m_mall, point, SAGE_CHART_MARKER_SIZE, color);
            }
        } else {
            SageSeriesMarker::paint(painter, series.m_mall, points.last(), SAGE_CHART_MARKER_SIZE, color);
        }
        for (const SageSalesTrendLabel& label : std::as_const(m_cachedSeriesLabels)) {
            if (label.m_mall == series.m_mall) {
                painter.setPen(QPen(color, SAGE_CHART_LEADER_WIDTH));
                painter.drawLine(QLineF(label.m_end.x() + SAGE_CHART_LEADER_START_OFFSET, label.m_end.y(),
                                        label.m_end.x() + SAGE_CHART_LEADER_END_OFFSET, label.m_center));
            }
        }
    }
    painter.restore();
}

void SageSalesTrendChart::drawHoverMarkers(QPainter& painter) const
{
    if (m_hoverIndex == SAGE_INDEX_NONE) {
        return;
    }
    const QPen outline = hoverOutlinePen();
    for (const SageSalesTrendSeries& series : m_series) {
        if (m_hoverIndex < series.m_values.size()) {
            const QPointF point(binX(m_hoverIndex), valueY(series.m_values.at(m_hoverIndex)));
            SageSeriesMarker::paint(painter, series.m_mall, point, SAGE_CHART_HOVER_MARKER_SIZE, lineColor(series),
                                    outline);
        }
    }
}

void SageSalesTrendChart::drawAxisLabels(QPainter& painter) const
{
    painter.setFont(SageFontCatalog::font(SageFontRole::Caption));
    painter.setPen(SAGE_COLOR_SECONDARY_TEXT);
    const int halfLine = SAGE_CHART_TEXT_LINE_HEIGHT / SAGE_CENTER_DIVISOR;
    const int yLabelWidth = plotLeft() - SAGE_CHART_AXIS_LABEL_GAP;
    for (const SageSalesTrendYTick& tick : std::as_const(m_cachedYTicks)) {
        painter.drawText(QRect(SAGE_NO_MARGIN, tick.m_y - halfLine, yLabelWidth, SAGE_CHART_TEXT_LINE_HEIGHT),
                         Qt::AlignRight | Qt::AlignVCenter, tick.m_label);
    }
    const int halfLabel = SAGE_CHART_X_LABEL_WIDTH / SAGE_CENTER_DIVISOR;
    const int xLabelTop = plotBottom() + SAGE_CHART_X_LABEL_OFFSET;
    for (const SageSalesTrendXTick& tick : std::as_const(m_cachedXTicks)) {
        painter.drawText(QRect(tick.m_x - halfLabel, xLabelTop, SAGE_CHART_X_LABEL_WIDTH, SAGE_CHART_TEXT_LINE_HEIGHT),
                         Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextDontClip, tick.m_label);
    }
}

void SageSalesTrendChart::drawSeriesLabels(QPainter& painter) const
{
    painter.setFont(SageFontCatalog::font(SageFontRole::Caption));
    for (const SageSalesTrendLabel& label : std::as_const(m_cachedSeriesLabels)) {
        painter.setPen(label.m_textColor);
        painter.drawText(labelRect(label), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextDontClip, label.m_text);
    }
}

void SageSalesTrendChart::drawEmptyState(QPainter& painter) const
{
    const QRect area = plotRect();
    const QFont titleFont = SageFontCatalog::font(SageFontRole::BodyStrong);
    const QFont bodyFont = SageFontCatalog::font(SageFontRole::Caption);
    const int titleHeight = QFontMetrics(titleFont).height();
    const int bodyHeight = QFontMetrics(bodyFont).height();
    int blockHeight = titleHeight + SAGE_CHART_EMPTY_GAP + bodyHeight;
    if (hasEmptyProgress()) {
        blockHeight += SAGE_CHART_EMPTY_GAP + SAGE_CHART_EMPTY_PROGRESS_TOP + SAGE_STATUS_CARD_PROGRESS_HEIGHT;
    }
    const double titleTop = area.top() + static_cast<double>(area.height() - blockHeight) / SAGE_CENTER_DIVISOR;
    painter.setFont(titleFont);
    painter.setPen(SAGE_COLOR_TEXT_MUTED);
    painter.drawText(QRectF(area.left(), titleTop, area.width(), titleHeight), Qt::AlignCenter | Qt::TextDontClip,
                     emptyTitle());

    const double bodyTop = titleTop + titleHeight + SAGE_CHART_EMPTY_GAP;
    painter.setFont(bodyFont);
    painter.setPen(SAGE_COLOR_SECONDARY_TEXT);
    painter.drawText(QRectF(area.left(), bodyTop, area.width(), bodyHeight), Qt::AlignCenter | Qt::TextDontClip,
                     emptyBody());
    if (!hasEmptyProgress()) {
        return;
    }

    const double trackLeft =
        area.left() + static_cast<double>(area.width() - SAGE_CHART_EMPTY_PROGRESS_WIDTH) / SAGE_CENTER_DIVISOR;
    const double trackTop = bodyTop + bodyHeight + SAGE_CHART_EMPTY_GAP + SAGE_CHART_EMPTY_PROGRESS_TOP;
    painter.fillRect(QRectF(trackLeft, trackTop, SAGE_CHART_EMPTY_PROGRESS_WIDTH, SAGE_STATUS_CARD_PROGRESS_HEIGHT),
                     SAGE_COLOR_LIST_GRID);
    const double fillWidth = SAGE_CHART_EMPTY_PROGRESS_WIDTH * emptyProgressPercent() / SAGE_PERCENT_SCALE;
    painter.fillRect(QRectF(trackLeft, trackTop, fillWidth, SAGE_STATUS_CARD_PROGRESS_HEIGHT), SAGE_COLOR_PRIMARY);
}
