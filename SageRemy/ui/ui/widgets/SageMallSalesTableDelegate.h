#pragma once

#include <QColor>
#include <QFont>
#include <QPersistentModelIndex>
#include <QRect>
#include <QSize>
#include <QString>
#include <QStyleOptionButton>
#include <QStyledItemDelegate>

class QAbstractItemModel;
class QEvent;
class QModelIndex;
class QPainter;
class QStyleOptionViewItem;

class SageMallSalesTableDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit SageMallSalesTableDelegate(QObject* parent = nullptr);

    static QString elidedDetail(const QModelIndex& index, const QFont& font, int width);

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

signals:
    void openFolderRequested();

protected:
    bool editorEvent(QEvent* event, QAbstractItemModel* model, const QStyleOptionViewItem& option,
                     const QModelIndex& index) override;

private:
    static QColor markerColor(const QModelIndex& index);
    static QColor valueColor(const QModelIndex& index);
    static QColor deltaColor(const QModelIndex& index);
    static QRect textRect(const QRect& cellRect);
    static bool hasFolderButton(const QModelIndex& index);
    static QStyleOptionButton folderButtonOption();
    static int folderButtonWidth();
    static QRect folderButtonRect(const QRect& cellRect);
    static void drawText(QPainter* painter, const QModelIndex& index, const QRect& cellRect, const QFont& font,
                         const QColor& color);
    static void drawMallCell(QPainter* painter, const QModelIndex& index, const QRect& cellRect);
    static void drawStateCell(QPainter* painter, const QModelIndex& index, const QRect& cellRect);
    static void drawMessageCell(QPainter* painter, const QModelIndex& index, const QRect& cellRect);
    static void drawFolderButton(QPainter* painter, const QStyleOptionViewItem& option, const QColor& surface,
                                 bool isPressed);

private:
    QPersistentModelIndex m_pressedIndex{};
};
