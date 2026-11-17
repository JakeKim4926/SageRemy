#include "ui/window/SageMainWindow.h"

#include "SageDefine.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "ui/dashboard/SageDashboardController.h"
#include "ui/dialogs/SageMallConnectionDlg.h"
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
#include <optional>

SageMainWindow::SageMainWindow(SageDashboardController& dashboardController, QThreadPool& mallRequestPool,
                               const QList<const ISageMallConnectionChecker*>& mallConnectionCheckers, QWidget* parent)
    : QMainWindow(parent)
    , m_dashboardController(dashboardController)
    , m_mallRequestPool(mallRequestPool)
    , m_mallConnectionCheckers(mallConnectionCheckers)
{
    setWindowTitle(SAGE_UI_MAIN_WINDOW_TITLE);
    setMinimumSize(SAGE_MAIN_WINDOW_MIN_WIDTH, SAGE_MAIN_WINDOW_MIN_HEIGHT);
    resize(SAGE_MAIN_WINDOW_WIDTH, SAGE_MAIN_WINDOW_HEIGHT);
    createWidgets();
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

void SageMainWindow::onSidebarPanelMallConnectionRequested(SageMall mall)
{
    const ISageMallConnectionChecker* connectionChecker = findMallConnectionChecker(mall);
    if (connectionChecker == nullptr) {
        return;
    }
    SageMallConnectionDlg connectionDialog(*connectionChecker, m_mallRequestPool,
                                           m_dashboardController.orderPlaceSetting(mall), this);
    connectionDialog.exec();
    if (const std::optional<SageCafe24OrderPlaces> orderPlaces = connectionDialog.orderPlaces()) {
        m_dashboardController.changeOrderPlaces(*orderPlaces);
    }
}

void SageMainWindow::createWidgets()
{
    m_centralWidget = new QWidget(this);
    m_sidebarPanel = new SageSidebarPanel(m_centralWidget);
    m_sidebarDivider = new QFrame(m_centralWidget);
    m_sidebarDivider->setFrameShape(QFrame::VLine);
    m_sidebarDivider->setFixedWidth(SAGE_BORDER_THICKNESS);
    m_contentArea = new QWidget(m_centralWidget);
    m_headerPanel = new SageHeaderPanel(m_contentArea);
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
    connect(m_sidebarPanel, &SageSidebarPanel::mallConnectionRequested, this,
            &SageMainWindow::onSidebarPanelMallConnectionRequested);
    connect(&m_dashboardController, &SageDashboardController::statusTextChanged, m_statusLabel,
            &SageElidedLabel::setText);
    connect(m_headerPanel, &SageHeaderPanel::salesBasisChanged, &m_dashboardController,
            &SageDashboardController::setSalesBasis);
    connect(&m_dashboardController, &SageDashboardController::refundUndeductibleMallChanged, m_headerPanel,
            &SageHeaderPanel::setRefundUndeductedNoteVisible);
    m_headerPanel->setRefundUndeductedNoteVisible(m_dashboardController.hasRefundUndeductibleMall());
    m_headerPanel->setSalesBasis(m_dashboardController.salesBasis());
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
