#pragma once

#include <QAbstractItemDelegate>
#include <QSize>
#include <QStyleOptionMenuItem>

class QComboBox;
class QModelIndex;
class QPainter;
class QStyleOptionViewItem;

class SageComboItemDelegate : public QAbstractItemDelegate
{
    Q_OBJECT

public:
    explicit SageComboItemDelegate(QComboBox* comboBox);

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

private:
    QStyleOptionMenuItem menuItemOption(const QStyleOptionViewItem& option, const QModelIndex& index) const;

private:
    QComboBox* m_comboBox = nullptr;
};
