#include "ui/panels/SageSidebarPanel.h"

#include "SageDefine.h"
#include "core/auth/SageAuthSession.h"
#include "ui/dialogs/SageMessageBoxDlg.h"
#include "ui/models/SageSidebarModel.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageSidebarDelegate.h"
#include "ui/widgets/SageSurface.h"

#include <QAbstractItemView>
#include <QFrame>
#include <QItemSelectionModel>
#include <QModelIndex>
#include <QTreeView>
#include <QVBoxLayout>

SageSidebarPanel::SageSidebarPanel(const SageAuthSession& authSession, QWidget* parent)
    : QWidget(parent)
    , m_authSession(authSession)
{
    setFixedWidth(SAGE_SIDEBAR_WIDTH);
    createWidgets();
    createLayout();
    connectSignals();
    selectFirstMetric();
}

SageSalesMetric SageSidebarPanel::selectedMetric() const
{
    return m_selectedMetric;
}

void SageSidebarPanel::onMenuTreeSelectionChanged(const QItemSelection& selected, const QItemSelection& deselected)
{
    Q_UNUSED(deselected)
    if (selected.indexes().isEmpty()) {
        restoreLastMetric();
        return;
    }
    const QModelIndex index = selected.indexes().constFirst();
    const SageSidebarItemKind kind =
        index.data(static_cast<int>(SageSidebarRole::ItemKind)).value<SageSidebarItemKind>();
    if (kind == SageSidebarItemKind::Group) {
        return;
    }

    if (index.data(static_cast<int>(SageSidebarRole::LoginRequired)).toBool() && !m_authSession.isLoggedIn()) {
        SageMessageBoxDlg warningDialog(SageMessageIcon::Warning, SAGE_UI_LOGIN_REQUIRED, this);
        warningDialog.exec();
        restoreLastMetric();
        return;
    }

    if (kind == SageSidebarItemKind::MallConnection) {
        emit mallConnectionRequested(index.data(static_cast<int>(SageSidebarRole::Mall)).value<SageMall>());
        restoreLastMetric();
        return;
    }

    if (kind == SageSidebarItemKind::ChangePassword) {
        emit passwordChangeRequested();
        restoreLastMetric();
        return;
    }

    const SageSalesMetric metric = index.data(static_cast<int>(SageSidebarRole::Metric)).value<SageSalesMetric>();
    m_lastMetricIndex = index;
    if (m_selectedMetric == metric) {
        return;
    }
    m_selectedMetric = metric;
    emit metricSelected(metric);
}

void SageSidebarPanel::createWidgets()
{
    m_surface = new SageSurface(SageSurface::SageSurfaceVariant::Sidebar, this);

    m_titleLabel = new SageLabel(SageLabel::SageLabelVariant::SidebarLogo, SAGE_UI_APP_TITLE, m_surface);
    m_titleLabel->setFixedHeight(SAGE_HEADER_HEIGHT);
    m_titleLabel->setIndent(SAGE_SIDEBAR_PAD_X);
    m_titleLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    m_titleDivider = new QFrame(m_surface);
    m_titleDivider->setFrameShape(QFrame::HLine);
    m_titleDivider->setFixedHeight(SAGE_BORDER_THICKNESS);

    m_sidebarModel = new SageSidebarModel(this);
    m_menuTree = new QTreeView(m_surface);
    m_menuTree->setModel(m_sidebarModel);
    m_menuTree->setItemDelegate(new SageSidebarDelegate(m_menuTree));
    m_menuTree->setHeaderHidden(true);
    m_menuTree->setRootIsDecorated(false);
    m_menuTree->setItemsExpandable(false);
    m_menuTree->setIndentation(0);
    m_menuTree->setFrameShape(QFrame::NoFrame);
    m_menuTree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_menuTree->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_menuTree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_menuTree->expandAll();
}

void SageSidebarPanel::createLayout()
{
    QVBoxLayout* panelLayout = new QVBoxLayout(this);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->addWidget(m_surface);

    QVBoxLayout* surfaceLayout = new QVBoxLayout(m_surface);
    surfaceLayout->setContentsMargins(0, 0, 0, SAGE_MARGIN);
    surfaceLayout->setSpacing(0);
    surfaceLayout->addWidget(m_titleLabel);
    surfaceLayout->addWidget(m_titleDivider);
    surfaceLayout->addSpacing(SAGE_SIDEBAR_TREE_TOP_PAD - SAGE_BORDER_THICKNESS);
    surfaceLayout->addWidget(m_menuTree);
}

void SageSidebarPanel::connectSignals()
{
    connect(m_menuTree->selectionModel(), &QItemSelectionModel::selectionChanged, this,
            &SageSidebarPanel::onMenuTreeSelectionChanged);
}

void SageSidebarPanel::selectFirstMetric()
{
    const QModelIndex firstMetric = m_sidebarModel->firstMetricIndex();
    m_lastMetricIndex = firstMetric;
    m_selectedMetric = firstMetric.data(static_cast<int>(SageSidebarRole::Metric)).value<SageSalesMetric>();
    m_menuTree->setCurrentIndex(firstMetric);
}

void SageSidebarPanel::restoreLastMetric()
{
    m_menuTree->setCurrentIndex(m_lastMetricIndex);
}
