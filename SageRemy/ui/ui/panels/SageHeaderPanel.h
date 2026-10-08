#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QWidget>

class QFrame;
class SageAuthSession;
class SageBadge;
class SageButton;
class SageLabel;
class SageSurface;

class SageHeaderPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SageHeaderPanel(SageAuthSession& authSession, QWidget* parent = nullptr);

signals:
    void loginRequested();

public slots:
    void showMetric(SageSalesMetric metric);

private slots:
    void onLogoutButtonClicked();
    void onAuthSessionStateChanged();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    void updateAuthState();

private:
    SageAuthSession& m_authSession;
    SageSurface* m_surface = nullptr;
    QWidget* m_row = nullptr;
    SageLabel* m_titleLabel = nullptr;
    SageLabel* m_categoryLabel = nullptr;
    SageLabel* m_userLabel = nullptr;
    SageBadge* m_roleBadge = nullptr;
    SageButton* m_loginButton = nullptr;
    SageButton* m_logoutButton = nullptr;
    QFrame* m_bottomLine = nullptr;
};
