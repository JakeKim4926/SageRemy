#include "ui/widgets/SageMallErrorList.h"

#include "core/dashboard/SageSalesFormatter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageSeriesMarker.h"

#include <QFont>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPointF>

SageMallErrorList::SageMallErrorList(QWidget* parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
}

void SageMallErrorList::setErrorStatuses(const QList<SageMallSalesStatusDto>& errorStatuses)
{
    m_errorStatuses = errorStatuses;
    m_currentIndex = m_errorStatuses.isEmpty() ? SAGE_INDEX_NONE : SAGE_FIRST_INDEX;
    updateGeometry();
    update();
}

std::optional<SageMall> SageMallErrorList::currentMall() const
{
    if (m_currentIndex == SAGE_INDEX_NONE) {
        return std::nullopt;
    }
    return m_errorStatuses.at(m_currentIndex).m_mall;
}

void SageMallErrorList::setCurrentMall(SageMall mall)
{
    for (int itemIndex = SAGE_FIRST_INDEX; itemIndex < itemCount(); ++itemIndex) {
        if (m_errorStatuses.at(itemIndex).m_mall != mall) {
            continue;
        }
        if (itemIndex == m_currentIndex) {
            return;
        }
        m_currentIndex = itemIndex;
        update();
        emit currentMallChanged(mall);
        return;
    }
}

int SageMallErrorList::itemCount() const
{
    return static_cast<int>(m_errorStatuses.size());
}

QRect SageMallErrorList::itemRect(int itemIndex) const
{
    return {SAGE_NO_MARGIN, SAGE_ERROR_DETAIL_LIST_PAD_Y + itemIndex * SAGE_ERROR_DETAIL_ITEM_HEIGHT,
            width() - SAGE_BORDER_THICKNESS, SAGE_ERROR_DETAIL_ITEM_HEIGHT};
}

QSize SageMallErrorList::sizeHint() const
{
    return {SAGE_ERROR_DETAIL_LIST_WIDTH,
            SAGE_ERROR_DETAIL_LIST_PAD_Y + itemCount() * SAGE_ERROR_DETAIL_ITEM_HEIGHT + SAGE_ERROR_DETAIL_LIST_PAD_Y};
}

void SageMallErrorList::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.fillRect(rect(), SAGE_COLOR_LIST_ROW_ALT);
    painter.fillRect(QRect(width() - SAGE_BORDER_THICKNESS, SAGE_NO_MARGIN, SAGE_BORDER_THICKNESS, height()),
                     SAGE_COLOR_LIST_GRID);
    for (int itemIndex = SAGE_FIRST_INDEX; itemIndex < itemCount(); ++itemIndex) {
        paintItem(painter, itemIndex);
    }
}

void SageMallErrorList::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    for (int itemIndex = SAGE_FIRST_INDEX; itemIndex < itemCount(); ++itemIndex) {
        if (itemRect(itemIndex).contains(event->position().toPoint())) {
            selectItem(itemIndex);
            return;
        }
    }
}

void SageMallErrorList::keyPressEvent(QKeyEvent* event)
{
    if (m_currentIndex == SAGE_INDEX_NONE || (event->key() != Qt::Key_Up && event->key() != Qt::Key_Down)) {
        QWidget::keyPressEvent(event);
        return;
    }
    const int step = event->key() == Qt::Key_Up ? -SAGE_ERROR_DETAIL_LIST_KEY_STEP : SAGE_ERROR_DETAIL_LIST_KEY_STEP;
    const int itemIndex = m_currentIndex + step;
    if (itemIndex >= SAGE_FIRST_INDEX && itemIndex < itemCount()) {
        selectItem(itemIndex);
    }
    event->accept();
}

void SageMallErrorList::selectItem(int itemIndex)
{
    setCurrentMall(m_errorStatuses.at(itemIndex).m_mall);
}

void SageMallErrorList::paintItem(QPainter& painter, int itemIndex) const
{
    const QRect itemArea = itemRect(itemIndex);
    const bool isCurrent = itemIndex == m_currentIndex;
    if (isCurrent) {
        painter.fillRect(itemArea, SAGE_COLOR_LIST_HEADER);
        QRect accent = itemArea;
        accent.setWidth(SAGE_SELECTION_ACCENT_WIDTH);
        painter.fillRect(accent, SAGE_COLOR_PRIMARY);
    }

    const SageMallSalesStatusDto& status = m_errorStatuses.at(itemIndex);
    const QRect contentArea = itemArea.adjusted(SAGE_ERROR_DETAIL_ITEM_PAD_LEFT, SAGE_NO_MARGIN,
                                                -SAGE_ERROR_DETAIL_ITEM_PAD_RIGHT, SAGE_NO_MARGIN);
    const QPointF markerCenter(contentArea.left() +
                                   static_cast<double>(SAGE_MALL_MARKER_BOX_SIZE) / SAGE_CENTER_DIVISOR,
                               itemArea.top() + static_cast<double>(itemArea.height()) / SAGE_CENTER_DIVISOR);
    SageSeriesMarker::paint(painter, status.m_mall, markerCenter, SAGE_CHART_MARKER_SIZE,
                            SageSeriesMarker::seriesColor(status.m_mall));

    const int textLeft = contentArea.left() + SAGE_MALL_MARKER_BOX_SIZE + SAGE_MALL_MARKER_TEXT_GAP;
    const int textWidth = contentArea.right() + SAGE_RECT_EDGE_OFFSET - textLeft;
    const int textHeight =
        SAGE_ERROR_DETAIL_NAME_LINE_HEIGHT + SAGE_ERROR_DETAIL_ITEM_LINE_GAP + SAGE_ERROR_DETAIL_KIND_LINE_HEIGHT;
    const int nameTop = itemArea.top() + (itemArea.height() - textHeight) / SAGE_CENTER_DIVISOR;
    const QFont nameFont = SageFontCatalog::font(isCurrent ? SageFontRole::BodyStrong : SageFontRole::Body);
    painter.setFont(nameFont);
    painter.setPen(SAGE_COLOR_TEXT);
    painter.drawText(
        QRect(textLeft, nameTop, textWidth, SAGE_ERROR_DETAIL_NAME_LINE_HEIGHT), Qt::AlignLeft | Qt::AlignVCenter,
        QFontMetrics(nameFont).elidedText(SageSalesFormatter::mallShortName(status.m_mall), Qt::ElideRight, textWidth));

    const QFont kindFont = SageFontCatalog::font(SageFontRole::Caption);
    painter.setFont(kindFont);
    painter.setPen(SAGE_COLOR_ERROR);
    painter.drawText(QRect(textLeft, nameTop + SAGE_ERROR_DETAIL_NAME_LINE_HEIGHT + SAGE_ERROR_DETAIL_ITEM_LINE_GAP,
                           textWidth, SAGE_ERROR_DETAIL_KIND_LINE_HEIGHT),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QFontMetrics(kindFont).elidedText(SageSalesFormatter::mallErrorLabel(status.m_errorKind),
                                                       Qt::ElideRight, textWidth));
}
