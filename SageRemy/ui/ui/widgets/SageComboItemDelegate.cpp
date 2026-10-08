#include "ui/widgets/SageComboItemDelegate.h"

#include "ui/style/SageFontCatalog.h"

#include <QComboBox>
#include <QFontMetrics>
#include <QModelIndex>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionViewItem>

SageComboItemDelegate::SageComboItemDelegate(QComboBox* comboBox)
    : QAbstractItemDelegate(comboBox)
    , m_comboBox(comboBox)
{
}

void SageComboItemDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    const QStyleOptionMenuItem itemOption = menuItemOption(option, index);
    m_comboBox->style()->drawControl(QStyle::CE_MenuItem, &itemOption, painter, m_comboBox);
}

QSize SageComboItemDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    const QStyleOptionMenuItem itemOption = menuItemOption(option, index);
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::List));
    const QSize textSize(metrics.horizontalAdvance(itemOption.text), metrics.height());
    return m_comboBox->style()->sizeFromContents(QStyle::CT_MenuItem, &itemOption, textSize, m_comboBox);
}

QStyleOptionMenuItem SageComboItemDelegate::menuItemOption(const QStyleOptionViewItem& option,
                                                           const QModelIndex& index) const
{
    QStyleOptionMenuItem itemOption;
    itemOption.rect = option.rect;
    itemOption.palette = option.palette;
    itemOption.fontMetrics = option.fontMetrics;
    itemOption.direction = option.direction;
    itemOption.menuItemType = QStyleOptionMenuItem::Normal;
    itemOption.menuRect = option.rect;
    itemOption.text = index.data(Qt::DisplayRole).toString();
    itemOption.state = QStyle::State_None;
    if (option.state.testFlag(QStyle::State_Enabled) && index.flags().testFlag(Qt::ItemIsEnabled)) {
        itemOption.state |= QStyle::State_Enabled;
    }
    if (option.state.testFlag(QStyle::State_Selected)) {
        itemOption.state |= QStyle::State_Selected;
    }
    return itemOption;
}
