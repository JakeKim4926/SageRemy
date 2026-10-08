#pragma once

#include <QMainWindow>
#include <QSize>

class QFrame;
class SageAuthSession;
class SageDashboardController;
class SageDashboardPanel;
class SageHeaderPanel;
class SageLabel;
class SageSidebarPanel;
class SageUserService;

class SageMainWindow : public QMainWindow
{
    Q_OBJECT

public:
    SageMainWindow(const SageUserService& userService, SageAuthSession& authSession,
                   SageDashboardController& dashboardController, QWidget* parent = nullptr);

    static QSize initialSize(const QSize& availableSize);

private slots:
    void onHeaderPanelLoginRequested();
    void onSidebarPanelPasswordChangeRequested();

private:
    void createWidgets(SageAuthSession& authSession);
    void createLayout();
    void connectSignals();

private:
    const SageUserService& m_userService;
    SageAuthSession& m_authSession;
    SageDashboardController& m_dashboardController;
    QWidget* m_centralWidget = nullptr;
    SageSidebarPanel* m_sidebarPanel = nullptr;
    QFrame* m_sidebarDivider = nullptr;
    QWidget* m_contentArea = nullptr;
    SageHeaderPanel* m_headerPanel = nullptr;
    SageDashboardPanel* m_dashboardPanel = nullptr;
    SageLabel* m_statusLabel = nullptr;
};
