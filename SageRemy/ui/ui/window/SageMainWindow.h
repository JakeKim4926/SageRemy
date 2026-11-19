#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QList>
#include <QMainWindow>
#include <QMargins>
#include <QRect>

class ISageMallConnectionChecker;
class QFrame;
class QThreadPool;
class SageDashboardController;
class SageDashboardPanel;
class SageHeaderPanel;
class SageSidebarPanel;
class SageStatusBarPanel;

class SageMainWindow : public QMainWindow
{
    Q_OBJECT

public:
    SageMainWindow(SageDashboardController& dashboardController, QThreadPool& mallRequestPool,
                   const QList<const ISageMallConnectionChecker*>& mallConnectionCheckers, QWidget* parent = nullptr);

    static QRect fittedClientGeometry(const QRect& clientGeometry, const QMargins& frameMargins,
                                      const QRect& availableGeometry);

    void fitToAvailableScreen();

private slots:
    void onSidebarPanelMallConnectionRequested(SageMall mall);

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    const ISageMallConnectionChecker* findMallConnectionChecker(SageMall mall) const;

private:
    SageDashboardController& m_dashboardController;
    QThreadPool& m_mallRequestPool;
    QList<const ISageMallConnectionChecker*> m_mallConnectionCheckers{};
    QWidget* m_centralWidget = nullptr;
    SageSidebarPanel* m_sidebarPanel = nullptr;
    QFrame* m_sidebarDivider = nullptr;
    QWidget* m_contentArea = nullptr;
    SageHeaderPanel* m_headerPanel = nullptr;
    SageDashboardPanel* m_dashboardPanel = nullptr;
    SageStatusBarPanel* m_statusBarPanel = nullptr;
};
