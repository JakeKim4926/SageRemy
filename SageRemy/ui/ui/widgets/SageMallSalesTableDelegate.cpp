#include "ui/widgets/SageMallSalesTableDelegate.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "ui/models/SageMallSalesTableModel.h"
#include "ui/style/SageBadgePainter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageMallStateStyle.h"
#include "ui/style/SageSeriesMarker.h"
#include "ui/style/SageTableRowPainter.h"
#include "ui/widgets/SageBadge.h"

#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QApplication>
#include <QEvent>
#include <QFontMetrics>
#include <QHelpEvent>
#include <QModelIndex>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QToolTip>

#include <algorithm>

namespace {

SageMallSalesState stateOf(const QModelIndex& index)
{
    return index.data(static_cast<int>(SageMallSalesRole::State)).value<SageMallSalesState>();
}

}

SageMallSalesTableDelegate::SageMallSalesTableDelegate(QObject* parent)
    : QStyledItemDelegate(parent)
{
}

QString SageMallSalesTableDelegate::elidedCause(const QModelIndex& index, const QFont& font, int width)
{
    return QFontMetrics(font).elidedText(index.data().toString(), Qt::ElideRight,
                                         std::min(width, SAGE_DASH_MESSAGE_CAUSE_MAX_WIDTH));
}

QString SageMallSalesTableDelegate::causeToolTip(const QModelIndex& index, const QRect& cellRect)
{
    const QString cause = index.data().toString();
    const QFont causeFont = SageFontCatalog::font(SageFontRole::CaptionStrong);
    if (elidedCause(index, causeFont, messageTextRect(index, cellRect).width()) == cause) {
        return QString();
    }
    return index.data(Qt::ToolTipRole).toString();
}

QString SageMallSalesTableDelegate::elidedDetail(const QModelIndex& index, const QFont& font, int width)
{
    const QFontMetrics metrics(font);
    const QStringList forms = index.data(static_cast<int>(SageMallSalesRole::DetailForms)).toStringList();
    for (const QString& form : forms) {
        if (metrics.horizontalAdvance(form) <= width) {
            return form;
        }
    }
    const Qt::TextElideMode elideMode =
        stateOf(index) == SageMallSalesState::Unlinked ? Qt::ElideMiddle : Qt::ElideRight;
    return metrics.elidedText(forms.isEmpty() ? QString() : forms.constLast(), elideMode, width);
}

QColor SageMallSalesTableDelegate::deltaColor(const QModelIndex& index)
{
    const SageSalesDeltaDirection direction =
        index.data(static_cast<int>(SageMallSalesRole::DeltaDirection)).value<SageSalesDeltaDirection>();
    if (stateOf(index) != SageMallSalesState::Normal || direction == SageSalesDeltaDirection::NotCompared) {
        return SAGE_COLOR_SECONDARY_TEXT;
    }
    return direction == SageSalesDeltaDirection::Down ? SAGE_COLOR_ERROR : SAGE_COLOR_TEXT;
}

void SageMallSalesTableDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                                       const QModelIndex& index) const
{
    const QRect cellRect = option.rect;
    const QColor background = SageTableRowPainter::rowColor(option, index);
    painter->save();
    painter->fillRect(cellRect, background);
    const SageMallSalesColumn column = static_cast<SageMallSalesColumn>(index.column());
    if (column == SageMallSalesColumn::Value && index.data(static_cast<int>(SageMallSalesRole::IsMessage)).toBool()) {
        drawMessageCell(painter, index, cellRect);
        if (hasActionButton(index)) {
            drawActionButton(painter, option, index, background, m_pressedIndex == index);
        }
    } else {
        switch (column) {
        case SageMallSalesColumn::Rank:
        case SageMallSalesColumn::Previous:
            drawText(painter, index, cellRect, SageFontCatalog::font(SageFontRole::List), SAGE_COLOR_TEXT_MUTED);
            break;
        case SageMallSalesColumn::Mall:
            drawMallCell(painter, index, cellRect);
            break;
        case SageMallSalesColumn::Value:
        case SageMallSalesColumn::Share:
            drawText(painter, index, cellRect, SageFontCatalog::font(SageFontRole::List), valueColor(index));
            break;
        case SageMallSalesColumn::Delta:
            drawText(painter, index, cellRect, SageFontCatalog::font(SageFontRole::ListStrong), deltaColor(index));
            break;
        case SageMallSalesColumn::State:
            drawStateCell(painter, index, cellRect);
            break;
        case SageMallSalesColumn::Count:
            break;
        }
    }
    if (SageTableRowPainter::hasBottomLine(option, index)) {
        SageTableRowPainter::paintGridLine(*painter, cellRect);
    }
    painter->restore();
}

QSize SageMallSalesTableDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    return {QStyledItemDelegate::sizeHint(option, index).width(), SAGE_LIST_ROW_HEIGHT};
}

bool SageMallSalesTableDelegate::editorEvent(QEvent* event, QAbstractItemModel* model,
                                             const QStyleOptionViewItem& option, const QModelIndex& index)
{
    Q_UNUSED(model)
    if (event->type() != QEvent::MouseButtonPress && event->type() != QEvent::MouseButtonRelease) {
        return false;
    }
    const QMouseEvent* mouseEvent = static_cast<const QMouseEvent*>(event);
    if (mouseEvent->button() != Qt::LeftButton) {
        return false;
    }
    const bool isOnButton =
        hasActionButton(index) && actionButtonRect(index, option.rect).contains(mouseEvent->position().toPoint());
    if (event->type() == QEvent::MouseButtonPress) {
        if (!isOnButton) {
            return false;
        }
        m_pressedIndex = index;
        return true;
    }
    const bool wasPressed = m_pressedIndex.isValid() && m_pressedIndex == index;
    m_pressedIndex = QPersistentModelIndex();
    if (!wasPressed) {
        return false;
    }
    if (!isOnButton) {
        return true;
    }
    if (hasErrorDetailButton(index)) {
        emit errorDetailRequested(index.data(static_cast<int>(SageMallSalesRole::Mall)).value<SageMall>());
        return true;
    }
    emit openFolderRequested();
    return true;
}

bool SageMallSalesTableDelegate::helpEvent(QHelpEvent* event, QAbstractItemView* view,
                                           const QStyleOptionViewItem& option, const QModelIndex& index)
{
    if (event->type() != QEvent::ToolTip) {
        return QStyledItemDelegate::helpEvent(event, view, option, index);
    }
    const QString toolTip = causeToolTip(index, option.rect);
    if (toolTip.isEmpty()) {
        QToolTip::hideText();
        event->ignore();
        return true;
    }
    QToolTip::showText(event->globalPos(), toolTip, view->viewport(), option.rect);
    return true;
}

QColor SageMallSalesTableDelegate::markerColor(const QModelIndex& index)
{
    if (!index.data(static_cast<int>(SageMallSalesRole::HasData)).toBool()) {
        return SAGE_COLOR_SERIES_INACTIVE;
    }
    if (stateOf(index) == SageMallSalesState::Refreshing) {
        return SAGE_COLOR_SERIES_REFRESHING;
    }
    return SageSeriesMarker::seriesColor(index.data(static_cast<int>(SageMallSalesRole::Mall)).value<SageMall>());
}

QColor SageMallSalesTableDelegate::valueColor(const QModelIndex& index)
{
    return stateOf(index) == SageMallSalesState::Normal ? SAGE_COLOR_TEXT : SAGE_COLOR_SECONDARY_TEXT;
}

QRect SageMallSalesTableDelegate::textRect(const QRect& cellRect)
{
    return cellRect.adjusted(SAGE_LIST_CELL_LEFT_PAD, SAGE_NO_MARGIN, -SAGE_LIST_CELL_RIGHT_PAD, SAGE_NO_MARGIN);
}

bool SageMallSalesTableDelegate::hasActionButton(const QModelIndex& index)
{
    return index.data(static_cast<int>(SageMallSalesRole::HasFolderAction)).toBool() || hasErrorDetailButton(index);
}

bool SageMallSalesTableDelegate::hasErrorDetailButton(const QModelIndex& index)
{
    return index.data(static_cast<int>(SageMallSalesRole::HasErrorDetailAction)).toBool();
}

QString SageMallSalesTableDelegate::actionButtonText(const QModelIndex& index)
{
    return hasErrorDetailButton(index) ? SAGE_UI_ERROR_DETAIL_BUTTON : SAGE_UI_OPEN_FOLDER;
}

QStyleOptionButton SageMallSalesTableDelegate::actionButtonOption(const QString& text)
{
    QStyleOptionButton buttonOption;
    buttonOption.text = text;
    buttonOption.fontMetrics = QFontMetrics(SageFontCatalog::font(SageFontRole::Body));
    buttonOption.features = QStyleOptionButton::Flat;
    buttonOption.state = QStyle::State_Enabled;
    return buttonOption;
}

int SageMallSalesTableDelegate::actionButtonWidth(const QString& text)
{
    const QStyleOptionButton buttonOption = actionButtonOption(text);
    const QSize textSize = buttonOption.fontMetrics.size(Qt::TextShowMnemonic, buttonOption.text);
    const QSize buttonSize =
        QApplication::style()->sizeFromContents(QStyle::CT_PushButton, &buttonOption, textSize, nullptr);
    return std::max(SAGE_STATUS_CARD_ACTION_WIDTH, buttonSize.width());
}

QRect SageMallSalesTableDelegate::actionButtonRect(const QModelIndex& index, const QRect& cellRect)
{
    const int buttonWidth = actionButtonWidth(actionButtonText(index));
    return {cellRect.right() + SAGE_RECT_EDGE_OFFSET - SAGE_LIST_CELL_RIGHT_PAD - buttonWidth,
            cellRect.top() + (cellRect.height() - SAGE_BUTTON_HEIGHT) / SAGE_CENTER_DIVISOR, buttonWidth,
            SAGE_BUTTON_HEIGHT};
}

void SageMallSalesTableDelegate::drawText(QPainter* painter, const QModelIndex& index, const QRect& cellRect,
                                          const QFont& font, const QColor& color)
{
    const QRect area = textRect(cellRect);
    painter->setFont(font);
    painter->setPen(color);
    painter->drawText(area, index.data(Qt::TextAlignmentRole).value<Qt::Alignment>(),
                      QFontMetrics(font).elidedText(index.data().toString(), Qt::ElideRight, area.width()));
}

void SageMallSalesTableDelegate::drawMallCell(QPainter* painter, const QModelIndex& index, const QRect& cellRect)
{
    const QRect area = textRect(cellRect);
    const QPointF markerCenter(area.left() + static_cast<double>(SAGE_MALL_MARKER_BOX_SIZE) / SAGE_CENTER_DIVISOR,
                               area.top() + static_cast<double>(area.height()) / SAGE_CENTER_DIVISOR);
    SageSeriesMarker::paint(*painter, index.data(static_cast<int>(SageMallSalesRole::Mall)).value<SageMall>(),
                            markerCenter, SAGE_CHART_MARKER_SIZE, markerColor(index));
    const QRect nameArea = area.adjusted(SAGE_MALL_MARKER_BOX_SIZE + SAGE_MALL_MARKER_TEXT_GAP, SAGE_NO_MARGIN,
                                         SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    const QFont font = SageFontCatalog::font(SageFontRole::List);
    painter->setFont(font);
    painter->setPen(SAGE_COLOR_TEXT);
    painter->drawText(nameArea, Qt::AlignLeft | Qt::AlignVCenter,
                      QFontMetrics(font).elidedText(index.data().toString(), Qt::ElideRight, nameArea.width()));
}

void SageMallSalesTableDelegate::drawStateCell(QPainter* painter, const QModelIndex& index, const QRect& cellRect)
{
    const SageMallSalesState state = stateOf(index);
    const QString text = index.data().toString();
    if (state == SageMallSalesState::Normal) {
        painter->setFont(SageFontCatalog::font(SageFontRole::Caption));
        painter->setPen(SAGE_COLOR_SECONDARY_TEXT);
        painter->drawText(cellRect, Qt::AlignCenter, text);
        return;
    }
    const int badgeWidth = SageBadgePainter::badgeWidth(text, SAGE_LIST_BADGE_PAD_X);
    const QRect badgeRect(cellRect.left() + (cellRect.width() - badgeWidth) / SAGE_CENTER_DIVISOR,
                          cellRect.top() + (cellRect.height() - SAGE_LIST_BADGE_HEIGHT) / SAGE_CENTER_DIVISOR,
                          badgeWidth, SAGE_LIST_BADGE_HEIGHT);
    SageBadgePainter::paint(*painter, badgeRect, text,
                            SageBadge::variantColors(SageMallStateStyle::badgeVariant(state)), SAGE_LIST_BADGE_RADIUS);
}

QRect SageMallSalesTableDelegate::messageTextRect(const QModelIndex& index, const QRect& cellRect)
{
    QRect area = textRect(cellRect);
    if (hasActionButton(index)) {
        area.setRight(actionButtonRect(index, cellRect).left() - SAGE_DASH_MESSAGE_GAP - SAGE_RECT_EDGE_OFFSET);
    }
    return area;
}

void SageMallSalesTableDelegate::drawMessageCell(QPainter* painter, const QModelIndex& index, const QRect& cellRect)
{
    const QRect area = messageTextRect(index, cellRect);
    const QFont causeFont = SageFontCatalog::font(SageFontRole::CaptionStrong);
    const QString cause = elidedCause(index, causeFont, area.width());
    const int causeWidth = QFontMetrics(causeFont).horizontalAdvance(cause);
    painter->setFont(causeFont);
    painter->setPen(stateOf(index) == SageMallSalesState::Error ? SAGE_COLOR_ERROR : SAGE_COLOR_TEXT);
    painter->drawText(QRect(area.left(), area.top(), causeWidth, area.height()), Qt::AlignLeft | Qt::AlignVCenter,
                      cause);

    const QRect detailArea =
        area.adjusted(causeWidth + SAGE_DASH_MESSAGE_GAP, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    const QFont detailFont = SageFontCatalog::font(SageFontRole::Caption);
    painter->setFont(detailFont);
    painter->setPen(SAGE_COLOR_TEXT_MUTED);
    painter->drawText(detailArea, Qt::AlignLeft | Qt::AlignVCenter,
                      elidedDetail(index, detailFont, detailArea.width()));
}

void SageMallSalesTableDelegate::drawActionButton(QPainter* painter, const QStyleOptionViewItem& option,
                                                  const QModelIndex& index, const QColor& surface, bool isPressed)
{
    QStyleOptionButton buttonOption = actionButtonOption(actionButtonText(index));
    buttonOption.rect = actionButtonRect(index, option.rect);
    buttonOption.palette = option.palette;
    buttonOption.palette.setColor(QPalette::Window, surface);
    buttonOption.palette.setColor(QPalette::ButtonText, SAGE_COLOR_PRIMARY);
    buttonOption.state |= isPressed ? QStyle::State_Sunken : QStyle::State_Raised;
    painter->setFont(SageFontCatalog::font(SageFontRole::Body));
    QApplication::style()->drawControl(QStyle::CE_PushButton, &buttonOption, painter, nullptr);
}
