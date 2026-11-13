#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QItemSelection>
#include <QPersistentModelIndex>
#include <QWidget>

class QFrame;
class QTreeView;
class SageLabel;
class SageSidebarModel;
class SageSurface;

class SageSidebarPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SageSidebarPanel(QWidget* parent = nullptr);

    SageSalesMetric selectedMetric() const;

signals:
    void metricSelected(SageSalesMetric metric);
    void mallConnectionRequested(SageMall mall);

private slots:
    void onMenuTreeSelectionChanged(const QItemSelection& selected, const QItemSelection& deselected);

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    void selectFirstMetric();
    void restoreLastMetric();

private:
    SageSurface* m_surface = nullptr;
    SageLabel* m_titleLabel = nullptr;
    QFrame* m_titleDivider = nullptr;
    SageSidebarModel* m_sidebarModel = nullptr;
    QTreeView* m_menuTree = nullptr;
    QPersistentModelIndex m_lastMetricIndex{};
    SageSalesMetric m_selectedMetric = SageSalesMetric::Revenue;
};
