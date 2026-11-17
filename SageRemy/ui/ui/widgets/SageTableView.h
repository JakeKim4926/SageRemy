#pragma once

#include "SageDefine.h"

#include <QList>
#include <QMetaObject>
#include <QPersistentModelIndex>
#include <QTableView>

class QAbstractItemModel;
class QEvent;
class QMouseEvent;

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
    void setFooterLineOverlap(bool enabled);
    int hoveredRow() const;
    bool hasRowBottomLine(int row) const;
    int contentHeightForRows(int rowCount) const;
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
    void disconnectModel();

private:
    QList<SageTableColumnSpec> m_columnSpecs;
    int m_hoveredRow = SAGE_INDEX_NONE;
    bool m_hasFooterLineOverlap = false;
    QPersistentModelIndex m_pressedIndex{};
    QList<QMetaObject::Connection> m_modelConnections{};
};
