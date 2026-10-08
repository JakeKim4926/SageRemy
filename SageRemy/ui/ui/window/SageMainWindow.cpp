#include "ui/window/SageMainWindow.h"

#include "SageDefine.h"
#include "ui/dashboard/SageDashboardController.h"
#include "ui/dialogs/SageLoginDlg.h"
#include "ui/dialogs/SagePasswordChangeDlg.h"
#include "ui/panels/SageDashboardPanel.h"
#include "ui/panels/SageHeaderPanel.h"
#include "ui/panels/SageSidebarPanel.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageStyleDefine.h"
#include "ui/widgets/SageLabel.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QRect>
#include <QScreen>
#include <QSizePolicy>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

SageMainWindow::SageMainWindow(const SageUserService& userService, SageAuthSession& authSession,
                               SageDashboardController& dashboardController, QWidget* parent)
    : QMainWindow(parent)
    , m_userService(userService)
    , m_authSession(authSession)
    , m_dashboardController(dashboardController)
{
    setWindowTitle(SAGE_UI_MAIN_WINDOW_TITLE);
    setMinimumSize(SAGE_MAIN_WINDOW_MIN_WIDTH, SAGE_MAIN_WINDOW_MIN_HEIGHT);
    resize(initialSize(screen()->availableGeometry().size()));
    createWidgets(authSession);
    createLayout();
    connectSignals();
}

QSize SageMainWindow::initialSize(const QSize& availableSize)
{
    return QSize(SAGE_MAIN_WINDOW_WIDTH, SAGE_MAIN_WINDOW_HEIGHT).boundedTo(availableSize);
}

void SageMainWindow::onHeaderPanelLoginRequested()
{
    SageLoginDlg loginDialog(m_userService, m_authSession, this);
    loginDialog.exec();
}

void SageMainWindow::onSidebarPanelPasswordChangeRequested()
{
    SagePasswordChangeDlg passwordDialog(m_userService, m_authSession, this);
    passwordDialog.exec();
}

void SageMainWindow::createWidgets(SageAuthSession& authSession)
{
    m_centralWidget = new QWidget(this);
    m_sidebarPanel = new SageSidebarPanel(authSession, m_centralWidget);
    m_sidebarDivider = new QFrame(m_centralWidget);
    m_sidebarDivider->setFrameShape(QFrame::VLine);
    m_sidebarDivider->setFixedWidth(SAGE_BORDER_THICKNESS);
    m_contentArea = new QWidget(m_centralWidget);
    m_headerPanel = new SageHeaderPanel(authSession, m_contentArea);
    m_dashboardPanel = new SageDashboardPanel(m_dashboardController, m_contentArea);
    setCentralWidget(m_centralWidget);
    statusBar()->setSizeGripEnabled(false);
    statusBar()->setFixedHeight(SAGE_STATUS_BAR_HEIGHT);
    m_statusLabel = new SageLabel(SageLabel::SageLabelVariant::Hint, m_dashboardController.statusText(), statusBar());
    m_statusLabel->setIndent(SAGE_CONTENT_PAD_X - SAGE_QT_STATUS_BAR_ITEM_OFFSET);
    m_statusLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    statusBar()->addWidget(m_statusLabel, 1);
}

void SageMainWindow::createLayout()
{
    QHBoxLayout* layout = new QHBoxLayout(m_centralWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_sidebarPanel);
    layout->addWidget(m_sidebarDivider);
    layout->addWidget(m_contentArea);

    QVBoxLayout* contentLayout = new QVBoxLayout(m_contentArea);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    contentLayout->addWidget(m_headerPanel);
    contentLayout->addWidget(m_dashboardPanel);
}

void SageMainWindow::connectSignals()
{
    connect(m_sidebarPanel, &SageSidebarPanel::metricSelected, m_headerPanel, &SageHeaderPanel::showMetric);
    connect(m_sidebarPanel, &SageSidebarPanel::metricSelected, &m_dashboardController,
            &SageDashboardController::setMetric);
    connect(m_headerPanel, &SageHeaderPanel::loginRequested, this, &SageMainWindow::onHeaderPanelLoginRequested);
    connect(m_sidebarPanel, &SageSidebarPanel::passwordChangeRequested, this,
            &SageMainWindow::onSidebarPanelPasswordChangeRequested);
    connect(&m_dashboardController, &SageDashboardController::statusTextChanged, m_statusLabel, &SageLabel::setText);
    m_headerPanel->showMetric(m_sidebarPanel->selectedMetric());
    m_dashboardController.setMetric(m_sidebarPanel->selectedMetric());
}
