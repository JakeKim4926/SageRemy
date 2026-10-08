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

void SageMallCompareCard::setPeriod(SageSalesPeriod period)
{
    m_period = period;
    updatePeriodText();
    update();
}

void SageMallCompareCard::setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses)
{
    const SageSalesMetric metric = summary.metric();
    const SageMallSalesBoard board(summary, statuses);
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
            row.m_value = SageSalesFormatter::formatValueWithUnit(metric, boardRow.m_entry.m_value);
            row.m_hasBar = true;
            row.m_barRatio =
                maxValue > SAGE_SALES_EMPTY_VALUE ? boardRow.m_entry.m_value / maxValue : SAGE_SALES_EMPTY_VALUE;
            row.m_barColor = isRefreshing ? SAGE_COLOR_COMPARE_BAR_REFRESHING : SageSeriesMarker::seriesColor(mall);
        } else {
            row.m_markerColor = SAGE_COLOR_SERIES_INACTIVE;
            row.m_value = SAGE_UI_AMOUNT_EMPTY_MARK;
            row.m_status = SAGE_UI_SALES_PAIR_FORMAT.arg(SageSalesFormatter::mallStateLabel(boardRow.m_status.m_state),
                                                         SageSalesFormatter::mallStateCause(boardRow.m_status));
        }
        m_rows.append(row);
    }

    m_isAdditive = SageSalesSummary::isAdditiveMetric(metric);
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

QSize SageMallCompareCard::sizeHint() const
{
    return {SAGE_COMPARE_CARD_WIDTH, SAGE_CARD_HEADER_HEIGHT + SAGE_BORDER_THICKNESS};
}

QSize SageMallCompareCard::minimumSizeHint() const
{
    return sizeHint();
}

void SageMallCompareCard::paintEvent(QPaintEvent* event)
{
    SageTitledCard::paintEvent(event);
    QPainter painter(this);
    const QRect body = bodyRect();
    const QRect content =
        body.adjusted(SAGE_CARD_PADDING, SAGE_COMPARE_BODY_PAD_Y, -SAGE_CARD_PADDING, -SAGE_COMPARE_BODY_PAD_Y);
    const int rowHeight = SAGE_COMPARE_ROW_TITLE_HEIGHT + SAGE_COMPARE_ROW_GAP + SAGE_COMPARE_BAR_HEIGHT;
    QList<int> itemHeights(m_rows.size(), rowHeight);
    if (m_hasReference) {
        itemHeights.append(referenceLegendHeight());
    }
    int itemsHeight = SAGE_NO_MARGIN;
    for (const int itemHeight : std::as_const(itemHeights)) {
        itemsHeight += itemHeight;
    }
    const double freeHeight = static_cast<double>(std::max(SAGE_NO_MARGIN, content.height() - itemsHeight));
    const double gap = freeHeight / static_cast<double>(itemHeights.size() + SAGE_SPACE_EVENLY_EXTRA_GAPS);

    painter.save();
    painter.setClipRect(body);
    double top = content.top() + gap;
    for (int itemIndex = SAGE_FIRST_INDEX; itemIndex < itemHeights.size(); ++itemIndex) {
        const QRect itemRect(content.left(), qRound(top), content.width(), itemHeights.at(itemIndex));
        if (itemIndex < m_rows.size()) {
            drawRow(painter, itemRect, m_rows.at(itemIndex));
        } else {
            drawReferenceLegend(painter, itemRect);
        }
        top += itemHeights.at(itemIndex) + gap;
    }
    painter.restore();
}

void SageMallCompareCard::updatePeriodText()
{
    const QString totalName = m_isAdditive ? SAGE_UI_SALES_TOTAL_SUM : SAGE_UI_SALES_PERIOD_AVERAGE;
    setNote(SAGE_UI_SALES_PAIR_FORMAT.arg(SageSalesFormatter::periodLabel(m_period), totalName));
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

    const QRect barRect(rowRect.left(), titleRect.top() + SAGE_COMPARE_ROW_TITLE_HEIGHT + SAGE_COMPARE_ROW_GAP,
                        rowRect.width(), SAGE_COMPARE_BAR_HEIGHT);
    if (!row.m_hasBar) {
        const QFont statusFont = SageFontCatalog::font(SageFontRole::Caption);
        painter.setFont(statusFont);
        painter.setPen(SAGE_COLOR_SECONDARY_TEXT);
        painter.drawText(barRect, Qt::AlignLeft | Qt::AlignVCenter,
                         QFontMetrics(statusFont).elidedText(row.m_status, Qt::ElideRight, barRect.width()));
        return;
    }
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

int SageMallCompareCard::referenceLegendHeight()
{
    return std::max(QFontMetrics(SageFontCatalog::font(SageFontRole::Caption)).height(),
                    SAGE_COMPARE_REF_LEGEND_HEIGHT);
}
