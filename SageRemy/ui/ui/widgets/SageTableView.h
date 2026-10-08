#pragma once

#include "SageDefine.h"

#include <QList>
#include <QPersistentModelIndex>
#include <QTableView>

class QAbstractItemModel;
class QEvent;
class QMouseEvent;
class SageResultTableDelegate;

struct SageTableColumnSpec
{
    int m_width = 0;
    bool m_isStretch = false;
};

class SageTableView : public QTableView
{
    Q_OBJECT

public:
    explicit SageTableView(QWidget* parent = nullptr);

    void setColumnSpecs(const QList<SageTableColumnSpec>& columnSpecs);
    void setRowSeparator(bool enabled);
    void setFooterLineOverlap(bool enabled);
    int hoveredRow() const;
    bool hasRowBottomLine(int row) const;
    int rowAreaHeight(int rowCount) const;
    void setModel(QAbstractItemModel* model) override;

signals:
    void columnPositionsChanged();

protected:
    bool viewportEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private slots:
    void onModelRowsChanged();

private:
    void applyColumnWidths();
    void applyRowHeights();
    void setHoveredRow(int row);

private:
    SageResultTableDelegate* m_delegate = nullptr;
    QList<SageTableColumnSpec> m_columnSpecs;
    int m_hoveredRow = SAGE_INDEX_NONE;
    bool m_hasFooterLineOverlap = false;
    QPersistentModelIndex m_pressedIndex{};
};
