#include "ui/window/SageMainWindow.h"

#include "SageDefine.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "ui/dashboard/SageDashboardController.h"
#include "ui/dialogs/SageLoginDlg.h"
#include "ui/dialogs/SageMallConnectionDlg.h"
#include "ui/dialogs/SagePasswordChangeDlg.h"
#include "ui/panels/SageDashboardPanel.h"
#include "ui/panels/SageHeaderPanel.h"
#include "ui/panels/SageSidebarPanel.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageStyleDefine.h"
#include "ui/widgets/SageElidedLabel.h"
#include "ui/widgets/SageLabel.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QMargins>
#include <QPoint>
#include <QRect>
#include <QScreen>
#include <QSize>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>

SageMainWindow::SageMainWindow(const SageUserService& userService, SageAuthSession& authSession,
                               SageDashboardController& dashboardController,
                               const QList<const ISageMallConnectionChecker*>& mallConnectionCheckers, QWidget* parent)
    : QMainWindow(parent)
    , m_userService(userService)
    , m_authSession(authSession)
    , m_dashboardController(dashboardController)
    , m_mallConnectionCheckers(mallConnectionCheckers)
{
    setWindowTitle(SAGE_UI_MAIN_WINDOW_TITLE);
    setMinimumSize(SAGE_MAIN_WINDOW_MIN_WIDTH, SAGE_MAIN_WINDOW_MIN_HEIGHT);
    resize(SAGE_MAIN_WINDOW_WIDTH, SAGE_MAIN_WINDOW_HEIGHT);
    createWidgets(authSession);
    createLayout();
    connectSignals();
}

QRect SageMainWindow::fittedClientGeometry(const QRect& clientGeometry, const QMargins& frameMargins,
                                           const QRect& availableGeometry)
{
    if (availableGeometry.contains(clientGeometry.marginsAdded(frameMargins))) {
        return clientGeometry;
    }
    const QSize clientSize = clientGeometry.size()
                                 .boundedTo(availableGeometry.size().shrunkBy(frameMargins))
                                 .expandedTo(QSize(SAGE_MAIN_WINDOW_MIN_WIDTH, SAGE_MAIN_WINDOW_MIN_HEIGHT));
    const QSize frameSize = clientSize.grownBy(frameMargins);
    // 남는 공간이 없으면 위 · 왼쪽 끝에 맞춰 제목줄을 화면 안에 둔다 — 넘치는 쪽은 아래 · 오른쪽뿐
    const QPoint frameTopLeft(
        availableGeometry.left() +
            std::max((availableGeometry.width() - frameSize.width()) / SAGE_CENTER_DIVISOR, SAGE_NO_MARGIN),
        availableGeometry.top() +
            std::max((availableGeometry.height() - frameSize.height()) / SAGE_CENTER_DIVISOR, SAGE_NO_MARGIN));
    return QRect(frameTopLeft + QPoint(frameMargins.left(), frameMargins.top()), clientSize);
}

void SageMainWindow::fitToAvailableScreen()
{
    const QRect frame = frameGeometry();
    const QRect client = geometry();
    const QMargins frameMargins(client.left() - frame.left(), client.top() - frame.top(),
                                frame.right() - client.right(), frame.bottom() - client.bottom());
    setGeometry(fittedClientGeometry(client, frameMargins, screen()->availableGeometry()));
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

void SageMainWindow::onSidebarPanelMallConnectionRequested(SageMall mall)
{
    const ISageMallConnectionChecker* connectionChecker = findMallConnectionChecker(mall);
    if (connectionChecker == nullptr) {
        return;
    }
    SageMallConnectionDlg connectionDialog(*connectionChecker, this);
    connectionDialog.exec();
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
    m_statusLabel =
        new SageElidedLabel(SageLabel::SageLabelVariant::Hint, m_dashboardController.statusText(), statusBar());
    m_statusLabel->setIndent(SAGE_CONTENT_PAD_X - SAGE_QT_STATUS_BAR_ITEM_OFFSET);
    m_statusLabel->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN,
                                      SAGE_CONTENT_PAD_X - SAGE_QT_STATUS_BAR_ITEM_RIGHT_OFFSET, SAGE_NO_MARGIN);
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
    connect(m_sidebarPanel, &SageSidebarPanel::mallConnectionRequested, this,
            &SageMainWindow::onSidebarPanelMallConnectionRequested);
    connect(&m_dashboardController, &SageDashboardController::statusTextChanged, m_statusLabel,
            &SageElidedLabel::setText);
    m_headerPanel->showMetric(m_sidebarPanel->selectedMetric());
    m_dashboardController.setMetric(m_sidebarPanel->selectedMetric());
}

const ISageMallConnectionChecker* SageMainWindow::findMallConnectionChecker(SageMall mall) const
{
    for (const ISageMallConnectionChecker* connectionChecker : m_mallConnectionCheckers) {
        if (connectionChecker->mall() == mall) {
            return connectionChecker;
        }
    }
    return nullptr;
}
