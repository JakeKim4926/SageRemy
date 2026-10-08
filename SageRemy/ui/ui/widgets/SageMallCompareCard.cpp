#include "ui/widgets/SageMallCompareCard.h"

#include "SageDefine.h"
#include "core/dashboard/SageMallSalesBoard.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageSeriesMarker.h"

#include <QFont>
#include <QFontMetrics>
#include <QList>
#include <QPainter>
#include <QPointF>
#include <QSizePolicy>
#include <QWidget>
#include <QtMath>

#include <algorithm>
#include <utility>

SageMallCompareCard::SageMallCompareCard(QWidget* parent)
    : SageTitledCard(SAGE_UI_SALES_COMPARE_TITLE, SAGE_COMPARE_HEADER_GAP, parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    updatePeriodText();
}

const QList<SageMallCompareRow>& SageMallCompareCard::rows() const
{
    return m_rows;
}

QString SageMallCompareCard::periodText() const
{
    return note();
}

bool SageMallCompareCard::hasReference() const
{
    return m_hasReference;
}

double SageMallCompareCard::referenceRatio() const
{
    return m_referenceRatio;
}

QString SageMallCompareCard::referenceText() const
{
    return m_referenceText;
}

bool SageMallCompareCard::isCompactLayout() const
{
    const int rowsHeight =
        static_cast<int>(m_rows.size()) * (normalRowHeight() + SAGE_COMPARE_ROW_GAP) - SAGE_COMPARE_ROW_GAP;
    const int referenceHeight = m_hasReference ? SAGE_COMPARE_ROW_GAP + SAGE_COMPARE_REF_ROW_HEIGHT : SAGE_NO_MARGIN;
    const int contentHeight = bodyRect().height() - SAGE_COMPARE_BODY_PAD_Y - SAGE_COMPARE_BODY_PAD_Y;
    return contentHeight < rowsHeight + referenceHeight;
}

bool SageMallCompareCard::hasReferenceLegend() const
{
    return m_hasReference && (!isCompactLayout() || hasCompactBars());
}

QList<QRect> SageMallCompareCard::itemRects() const
{
    const bool isCompact = isCompactLayout();
    const int padY = isCompact ? SAGE_COMPARE_COMPACT_PAD_V : SAGE_COMPARE_BODY_PAD_Y;
    const int gap = isCompact ? SAGE_COMPARE_COMPACT_ROW_GAP : SAGE_COMPARE_ROW_GAP;
    const QRect content = bodyRect().adjusted(SAGE_CARD_PADDING, padY, -SAGE_CARD_PADDING, -padY);
    QList<int> itemHeights(m_rows.size(), isCompact ? SAGE_COMPARE_COMPACT_ROW_HEIGHT : normalRowHeight());
    if (hasReferenceLegend()) {
        itemHeights.append(SAGE_COMPARE_REF_ROW_HEIGHT);
    }
    int groupHeight = SAGE_NO_MARGIN;
    for (const int itemHeight : std::as_const(itemHeights)) {
        groupHeight += itemHeight + gap;
    }
    groupHeight = std::max(SAGE_NO_MARGIN, groupHeight - gap);
    const int freeHeight = std::max(SAGE_NO_MARGIN, content.height() - groupHeight);

    QList<QRect> rects;
    int top = content.top() + qCeil(static_cast<double>(freeHeight) / SAGE_CENTER_DIVISOR);
    for (const int itemHeight : std::as_const(itemHeights)) {
        rects.append(QRect(content.left(), top, content.width(), itemHeight));
        top += itemHeight + gap;
    }
    return rects;
}

int SageMallCompareCard::compactNameWidth() const
{
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::List));
    int width = SAGE_COMPARE_NAME_WIDTH;
    for (const SageMallCompareRow& row : m_rows) {
        width = std::max(width, metrics.horizontalAdvance(row.m_name));
    }
    return width;
}

int SageMallCompareCard::compactValueWidth() const
{
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::ListStrong));
    int width = SAGE_COMPARE_VALUE_WIDTH;
    for (const SageMallCompareRow& row : m_rows) {
        if (row.m_hasBar) {
            width = std::max(width, metrics.horizontalAdvance(row.m_value));
        }
    }
    return width;
}

bool SageMallCompareCard::hasCompactBars() const
{
    const int rowWidth = bodyRect().width() - SAGE_CARD_PADDING - SAGE_CARD_PADDING;
    return canShowCompactBars(compactBarWidth(rowWidth, compactNameWidth(), compactValueWidth()));
}

void SageMallCompareCard::setPeriod(SageSalesPeriod period)
{
    m_period = period;
    updatePeriodText();
    update();
}

void SageMallCompareCard::setPeriodRange(const SageSalesPeriodRange& range)
{
    m_range = range;
    rebuildRows();
}

void SageMallCompareCard::setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses)
{
    m_summary = summary;
    m_statuses = statuses;
    rebuildRows();
}

int SageMallCompareCard::compactBarWidth(int rowWidth, int nameWidth, int valueWidth)
{
    return rowWidth - SAGE_MALL_MARKER_BOX_SIZE - nameWidth - valueWidth - SAGE_COMPARE_COMPACT_GAP -
           SAGE_COMPARE_COMPACT_GAP - SAGE_COMPARE_COMPACT_GAP;
}

bool SageMallCompareCard::canShowCompactBars(int barWidth)
{
    return barWidth >= SAGE_COMPARE_BAR_MIN_WIDTH;
}

QSize SageMallCompareCard::sizeHint() const
{
    return {SAGE_BORDER_THICKNESS + SAGE_COMPARE_CARD_WIDTH + SAGE_BORDER_THICKNESS,
            SAGE_CARD_HEADER_HEIGHT + SAGE_BORDER_THICKNESS};
}

QSize SageMallCompareCard::minimumSizeHint() const
{
    return sizeHint();
}

void SageMallCompareCard::paintEvent(QPaintEvent* event)
{
    SageTitledCard::paintEvent(event);
    QPainter painter(this);
    const bool isCompact = isCompactLayout();
    const QList<QRect> rects = itemRects();

    painter.save();
    painter.setClipRect(bodyRect());
    for (int itemIndex = SAGE_FIRST_INDEX; itemIndex < rects.size(); ++itemIndex) {
        const QRect& itemRect = rects.at(itemIndex);
        if (itemIndex >= m_rows.size()) {
            drawReferenceLegend(painter, itemRect);
        } else if (isCompact) {
            drawCompactRow(painter, itemRect, m_rows.at(itemIndex));
        } else {
            drawRow(painter, itemRect, m_rows.at(itemIndex));
        }
    }
    painter.restore();
}

void SageMallCompareCard::updatePeriodText()
{
    const QString totalName = m_isAdditive ? SAGE_UI_SALES_TOTAL_SUM : SAGE_UI_SALES_PERIOD_AVERAGE;
    const QString periodTotal = SAGE_UI_SALES_PAIR_FORMAT.arg(SageSalesFormatter::periodLabel(m_period), totalName);
    setNote(SAGE_UI_SALES_PAIR_FORMAT.arg(periodTotal,
                                          SAGE_UI_SALES_UNIT_NOTE_FORMAT.arg(SageSalesFormatter::unitLabel(m_unit))));
}

void SageMallCompareCard::rebuildRows()
{
    if (!m_summary.has_value()) {
        return;
    }
    const SageSalesSummary& summary = *m_summary;
    const SageSalesMetric metric = summary.metric();
    const SageMallSalesBoard board(summary, m_statuses);
    const QList<SageMallSalesBoardRow> rankedRows = board.rankedRows();
    double maxValue = SAGE_SALES_EMPTY_VALUE;
    for (const SageMallSalesBoardRow& boardRow : rankedRows) {
        if (boardRow.m_hasData) {
            maxValue = std::max(maxValue, boardRow.m_entry.m_value);
        }
    }

    m_rows.clear();
    for (const SageMallSalesBoardRow& boardRow : rankedRows) {
        const SageMall mall = boardRow.m_status.m_mall;
        const bool isRefreshing = boardRow.m_status.m_state == SageMallSalesState::Refreshing;
        SageMallCompareRow row;
        row.m_mall = mall;
        row.m_name = SageSalesFormatter::mallShortName(mall);
        row.m_valueColor =
            boardRow.m_status.m_state == SageMallSalesState::Normal ? SAGE_COLOR_TEXT : SAGE_COLOR_SECONDARY_TEXT;
        if (boardRow.m_hasData) {
            row.m_markerColor = isRefreshing ? SAGE_COLOR_SERIES_REFRESHING : SageSeriesMarker::seriesColor(mall);
            row.m_value = SageSalesFormatter::formatNumber(metric, boardRow.m_entry.m_value);
            row.m_hasBar = true;
            row.m_barRatio =
                maxValue > SAGE_SALES_EMPTY_VALUE ? boardRow.m_entry.m_value / maxValue : SAGE_SALES_EMPTY_VALUE;
            row.m_barColor = isRefreshing ? SAGE_COLOR_COMPARE_BAR_REFRESHING : SageSeriesMarker::seriesColor(mall);
        } else {
            row.m_markerColor = SAGE_COLOR_SERIES_INACTIVE;
            row.m_value = SAGE_UI_AMOUNT_EMPTY_MARK;
            row.m_status =
                SAGE_UI_SALES_PAIR_FORMAT.arg(SageSalesFormatter::mallStateLabel(boardRow.m_status.m_state),
                                              SageSalesFormatter::mallStateCause(boardRow.m_status, m_range));
        }
        m_rows.append(row);
    }

    m_isAdditive = SageSalesSummary::isAdditiveMetric(metric);
    m_unit = SageSalesFormatter::metricUnit(metric);
    m_hasReference =
        !m_isAdditive && board.dataMallCount() > SAGE_SALES_MALL_COUNT_NONE && maxValue > SAGE_SALES_EMPTY_VALUE;
    m_referenceRatio = m_hasReference ? summary.total() / maxValue : SAGE_SALES_EMPTY_VALUE;
    m_referenceText =
        m_hasReference
            ? SAGE_UI_SALES_REFERENCE_FORMAT.arg(SageSalesFormatter::formatValueWithUnit(metric, summary.total()))
            : QString();
    updatePeriodText();
    update();
}

void SageMallCompareCard::drawRow(QPainter& painter, const QRect& rowRect, const SageMallCompareRow& row) const
{
    const QRect titleRect(rowRect.left(), rowRect.top(), rowRect.width(), SAGE_COMPARE_ROW_TITLE_HEIGHT);
    const QPointF markerCenter(titleRect.left() + static_cast<double>(SAGE_MALL_MARKER_BOX_SIZE) / SAGE_CENTER_DIVISOR,
                               titleRect.top() + static_cast<double>(titleRect.height()) / SAGE_CENTER_DIVISOR);
    SageSeriesMarker::paint(painter, row.m_mall, markerCenter, SAGE_CHART_MARKER_SIZE, row.m_markerColor);

    const QFont valueFont = SageFontCatalog::font(SageFontRole::ListStrong);
    const int valueWidth = QFontMetrics(valueFont).horizontalAdvance(row.m_value);
    painter.setFont(valueFont);
    painter.setPen(row.m_valueColor);
    painter.drawText(titleRect, Qt::AlignRight | Qt::AlignVCenter, row.m_value);

    const QFont nameFont = SageFontCatalog::font(SageFontRole::List);
    const int nameLeft = titleRect.left() + SAGE_MALL_MARKER_BOX_SIZE + SAGE_MALL_MARKER_TEXT_GAP;
    const int nameWidth = titleRect.left() + titleRect.width() - nameLeft - valueWidth - SAGE_MALL_MARKER_TEXT_GAP;
    painter.setFont(nameFont);
    painter.setPen(SAGE_COLOR_TEXT);
    painter.drawText(QRect(nameLeft, titleRect.top(), nameWidth, titleRect.height()), Qt::AlignLeft | Qt::AlignVCenter,
                     QFontMetrics(nameFont).elidedText(row.m_name, Qt::ElideRight, nameWidth));

    const QRect barRect(rowRect.left(), titleRect.top() + SAGE_COMPARE_ROW_TITLE_HEIGHT + SAGE_COMPARE_TITLE_BAR_GAP,
                        rowRect.width(), SAGE_COMPARE_BAR_HEIGHT);
    if (!row.m_hasBar) {
        const QFont statusFont = SageFontCatalog::font(SageFontRole::Caption);
        painter.setFont(statusFont);
        painter.setPen(SAGE_COLOR_SECONDARY_TEXT);
        painter.drawText(barRect, Qt::AlignLeft | Qt::AlignVCenter,
                         QFontMetrics(statusFont).elidedText(row.m_status, Qt::ElideRight, barRect.width()));
        return;
    }
    drawBar(painter, barRect, row);
}

void SageMallCompareCard::drawCompactRow(QPainter& painter, const QRect& rowRect, const SageMallCompareRow& row) const
{
    const QPointF markerCenter(rowRect.left() + static_cast<double>(SAGE_MALL_MARKER_BOX_SIZE) / SAGE_CENTER_DIVISOR,
                               rowRect.top() + static_cast<double>(rowRect.height()) / SAGE_CENTER_DIVISOR);
    SageSeriesMarker::paint(painter, row.m_mall, markerCenter, SAGE_CHART_MARKER_SIZE, row.m_markerColor);

    const QFont nameFont = SageFontCatalog::font(SageFontRole::List);
    const int nameWidth = compactNameWidth();
    const QRect nameRect(rowRect.left() + SAGE_MALL_MARKER_BOX_SIZE + SAGE_COMPARE_COMPACT_GAP, rowRect.top(),
                         nameWidth, rowRect.height());
    painter.setFont(nameFont);
    painter.setPen(SAGE_COLOR_TEXT);
    painter.drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter,
                     QFontMetrics(nameFont).elidedText(row.m_name, Qt::ElideRight, nameWidth));

    const int afterNameLeft = nameRect.left() + nameRect.width() + SAGE_COMPARE_COMPACT_GAP;
    const int rowRight = rowRect.left() + rowRect.width();
    if (!row.m_hasBar) {
        const QFont statusFont = SageFontCatalog::font(SageFontRole::Caption);
        const int statusWidth = rowRight - afterNameLeft;
        painter.setFont(statusFont);
        painter.setPen(SAGE_COLOR_SECONDARY_TEXT);
        painter.drawText(QRect(afterNameLeft, rowRect.top(), statusWidth, rowRect.height()),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QFontMetrics(statusFont).elidedText(row.m_status, Qt::ElideRight, statusWidth));
        return;
    }

    const int valueWidth = compactValueWidth();
    const int barWidth = compactBarWidth(rowRect.width(), nameWidth, valueWidth);
    if (canShowCompactBars(barWidth)) {
        drawBar(painter,
                QRect(afterNameLeft, rowRect.top() + (rowRect.height() - SAGE_COMPARE_BAR_HEIGHT) / SAGE_CENTER_DIVISOR,
                      barWidth, SAGE_COMPARE_BAR_HEIGHT),
                row);
    }

    const QRect valueRect(rowRight - valueWidth, rowRect.top(), valueWidth, rowRect.height());
    painter.setFont(SageFontCatalog::font(SageFontRole::ListStrong));
    painter.setPen(row.m_valueColor);
    painter.drawText(valueRect, Qt::AlignRight | Qt::AlignVCenter, row.m_value);
}

void SageMallCompareCard::drawBar(QPainter& painter, const QRect& barRect, const SageMallCompareRow& row) const
{
    painter.fillRect(barRect, SAGE_COLOR_LIST_HEADER);
    painter.fillRect(QRect(barRect.left(), barRect.top(), qRound(barRect.width() * row.m_barRatio), barRect.height()),
                     row.m_barColor);
    if (m_hasReference) {
        const int referenceLeft = barRect.left() + qRound(barRect.width() * m_referenceRatio);
        painter.fillRect(QRect(referenceLeft, barRect.top() - SAGE_COMPARE_REF_OVERHANG, SAGE_COMPARE_REF_LINE_WIDTH,
                               barRect.height() + SAGE_COMPARE_REF_OVERHANG + SAGE_COMPARE_REF_OVERHANG),
                         SAGE_COLOR_TEXT);
    }
}

void SageMallCompareCard::drawReferenceLegend(QPainter& painter, const QRect& legendRect) const
{
    painter.fillRect(
        QRect(legendRect.left(),
              legendRect.top() + (legendRect.height() - SAGE_COMPARE_REF_LEGEND_HEIGHT) / SAGE_CENTER_DIVISOR,
              SAGE_COMPARE_REF_LINE_WIDTH, SAGE_COMPARE_REF_LEGEND_HEIGHT),
        SAGE_COLOR_TEXT);
    const int textLeft = legendRect.left() + SAGE_COMPARE_REF_LINE_WIDTH + SAGE_COMPARE_REF_LEGEND_GAP;
    const QFont font = SageFontCatalog::font(SageFontRole::Caption);
    const int textWidth = legendRect.left() + legendRect.width() - textLeft;
    painter.setFont(font);
    painter.setPen(SAGE_COLOR_SECONDARY_TEXT);
    painter.drawText(QRect(textLeft, legendRect.top(), textWidth, legendRect.height()),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QFontMetrics(font).elidedText(m_referenceText, Qt::ElideRight, textWidth));
}

int SageMallCompareCard::normalRowHeight()
{
    return SAGE_COMPARE_ROW_TITLE_HEIGHT + SAGE_COMPARE_TITLE_BAR_GAP + SAGE_COMPARE_BAR_HEIGHT;
}
