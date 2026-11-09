#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QItemSelection>
#include <QPersistentModelIndex>
#include <QWidget>

class QFrame;
class QTreeView;
class SageAuthSession;
class SageLabel;
class SageSidebarModel;
class SageSurface;

class SageSidebarPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SageSidebarPanel(const SageAuthSession& authSession, QWidget* parent = nullptr);

    SageSalesMetric selectedMetric() const;

signals:
    void metricSelected(SageSalesMetric metric);
    void passwordChangeRequested();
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
    const SageAuthSession& m_authSession;
    SageSurface* m_surface = nullptr;
    SageLabel* m_titleLabel = nullptr;
    QFrame* m_titleDivider = nullptr;
    SageSidebarModel* m_sidebarModel = nullptr;
    QTreeView* m_menuTree = nullptr;
    QPersistentModelIndex m_lastMetricIndex{};
    SageSalesMetric m_selectedMetric = SageSalesMetric::Revenue;
};
