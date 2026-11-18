#include "ui/panels/SageDashboardPanel.h"

#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/dashboard/SageDashboardController.h"
#include "ui/dialogs/SageMallErrorDetailDlg.h"
#include "ui/panels/SageMallSalesTablePanel.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageMallCompareCard.h"
#include "ui/widgets/SageSalesKpiStrip.h"
#include "ui/widgets/SageSalesPeriodBar.h"
#include "ui/widgets/SageSalesTrendCard.h"

#include <QDate>
#include <QDesktopServices>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QList>
#include <QString>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>

SageDashboardPanel::SageDashboardPanel(SageDashboardController& controller, QWidget* parent)
    : QWidget(parent)
    , m_controller(controller)
{
    createWidgets();
    createLayout();
    connectSignals();
    applyPeriod(m_periodBar->period(), m_periodBar->periodRange());
    m_controller.start(m_periodBar->periodRange());
}

void SageDashboardPanel::onPeriodBarPeriodChanged(SageSalesPeriod period, const SageSalesPeriodRange& range)
{
    applyPeriod(period, range);
    m_controller.changePeriod(range);
}

void SageDashboardPanel::onRefreshButtonClicked()
{
    const QDate previousLastDate = m_periodBar->periodRange().lastDate();
    m_periodBar->renewRangeToNow();
    applyPeriod(m_periodBar->period(), m_periodBar->periodRange());
    if (m_periodBar->periodRange().lastDate() != previousLastDate) {
        m_controller.changePeriod(m_periodBar->periodRange());
        return;
    }
    m_controller.refresh(m_periodBar->periodRange());
}

void SageDashboardPanel::onControllerStateChanged()
{
    m_periodBar->setMetric(m_controller.metric());
    const SageSalesSummary summary(m_controller.metric(), m_controller.salesBasis(), m_controller.salesList(),
                                   m_periodBar->periodRange());
    const QList<SageMallSalesStatusDto> statuses = m_controller.statuses();
    m_kpiStrip->setData(summary, statuses);
    m_trendCard->setData(summary, statuses);
    m_compareCard->setData(summary, statuses);
    m_tablePanel->setData(summary, statuses);

    const bool isBusy = m_controller.isBusy();
    m_refreshButton->setEnabled(!isBusy);
    m_refreshButton->setText(isBusy ? SAGE_UI_SALES_REFRESH_BUSY_BUTTON : SAGE_UI_SALES_REFRESH_BUTTON);
    m_syncLabel->setText(m_controller.syncText());
}

void SageDashboardPanel::showErrorDetail(SageMall mall)
{
    const QList<SageMallSalesStatusDto> errorStatuses = m_controller.errorStatuses();
    if (errorStatuses.isEmpty()) {
        return;
    }
    SageMallErrorDetailDlg errorDetailDialog(
        errorStatuses, mall, SageSalesFormatter::periodCaption(m_periodBar->period(), m_periodBar->periodRange()),
        m_controller.errorReportTime(), this);
    errorDetailDialog.exec();
}

void SageDashboardPanel::onTablePanelOpenSettingsFolderRequested()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(m_controller.settingsFilePath()).path()));
}

void SageDashboardPanel::createWidgets()
{
    m_periodBar = new SageSalesPeriodBar(this);
    m_syncLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, QString(), this);
    m_refreshButton = new SageButton(SAGE_UI_SALES_REFRESH_BUTTON, this);
    m_refreshButton->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    m_refreshButton->setMinimumWidth(SAGE_LOGIN_DLG_BTN_WIDTH);
    m_kpiStrip = new SageSalesKpiStrip(this);
    m_trendCard = new SageSalesTrendCard(this);
    m_compareCard = new SageMallCompareCard(this);
    m_tablePanel = new SageMallSalesTablePanel(this);
    m_tablePanel->setSettingsFilePath(m_controller.settingsFilePath());
}

void SageDashboardPanel::createLayout()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(SAGE_CONTENT_PAD_X, SAGE_CONTENT_PAD_Y, SAGE_CONTENT_PAD_X, SAGE_CONTENT_PAD_Y);
    layout->setSpacing(SAGE_CARD_GAP);

    QHBoxLayout* toolLayout = new QHBoxLayout();
    layout->addLayout(toolLayout);
    toolLayout->setSpacing(SAGE_DASH_TOOL_ROW_GAP);
    toolLayout->addWidget(m_periodBar, SAGE_LAYOUT_STRETCH);
    toolLayout->addWidget(m_syncLabel);
    toolLayout->addWidget(m_refreshButton);

    layout->addWidget(m_kpiStrip);

    QHBoxLayout* chartLayout = new QHBoxLayout();
    layout->addLayout(chartLayout, SAGE_LAYOUT_STRETCH);
    chartLayout->setSpacing(SAGE_CARD_GAP);
    chartLayout->addWidget(m_trendCard, SAGE_LAYOUT_STRETCH);
    chartLayout->addWidget(m_compareCard);

    layout->addWidget(m_tablePanel);
}

void SageDashboardPanel::connectSignals()
{
    connect(m_periodBar, &SageSalesPeriodBar::periodChanged, this, &SageDashboardPanel::onPeriodBarPeriodChanged);
    connect(m_refreshButton, &SageButton::clicked, this, &SageDashboardPanel::onRefreshButtonClicked);
    connect(&m_controller, &SageDashboardController::stateChanged, this, &SageDashboardPanel::onControllerStateChanged);
    connect(m_tablePanel, &SageMallSalesTablePanel::openSettingsFolderRequested, this,
            &SageDashboardPanel::onTablePanelOpenSettingsFolderRequested);
    connect(m_tablePanel, &SageMallSalesTablePanel::errorDetailRequested, this, &SageDashboardPanel::showErrorDetail);
}

void SageDashboardPanel::applyPeriod(SageSalesPeriod period, const SageSalesPeriodRange& range)
{
    m_kpiStrip->setPeriodRange(range);
    m_trendCard->setPeriodRange(range);
    m_compareCard->setPeriod(period);
    m_compareCard->setPeriodRange(range);
    m_tablePanel->setPeriodRange(range);
}
