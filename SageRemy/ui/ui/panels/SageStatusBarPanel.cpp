#include "ui/panels/SageStatusBarPanel.h"

#include "SageDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "ui/dashboard/SageDashboardController.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageStyleDefine.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageElidedLabel.h"
#include "ui/widgets/SageLabel.h"

#include <QHBoxLayout>
#include <QList>

SageStatusBarPanel::SageStatusBarPanel(SageDashboardController& controller, QWidget* parent)
    : QWidget(parent)
    , m_controller(controller)
{
    createWidgets();
    createLayout();
    connectSignals();
    updateErrorDetailButton();
}

SageElidedLabel& SageStatusBarPanel::statusLabel()
{
    return *m_statusLabel;
}

SageButton& SageStatusBarPanel::errorDetailButton()
{
    return *m_errorDetailButton;
}

void SageStatusBarPanel::onControllerStateChanged()
{
    updateErrorDetailButton();
}

void SageStatusBarPanel::onErrorDetailButtonClicked()
{
    const QList<SageMallSalesStatusDto> errorStatuses = m_controller.errorStatuses();
    if (errorStatuses.isEmpty()) {
        return;
    }
    emit errorDetailRequested(errorStatuses.constFirst().m_mall);
}

void SageStatusBarPanel::createWidgets()
{
    m_statusLabel = new SageElidedLabel(SageLabel::SageLabelVariant::Hint, m_controller.statusText(), this);
    m_statusLabel->setIndent(SAGE_CONTENT_PAD_X - SAGE_QT_STATUS_BAR_ITEM_OFFSET);
    m_errorDetailButton = new SageButton(SAGE_UI_ERROR_DETAIL_LINK, this);
    m_errorDetailButton->setVariant(SageButton::SageButtonVariant::Link);
}

void SageStatusBarPanel::createLayout()
{
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN,
                               SAGE_CONTENT_PAD_X - SAGE_QT_STATUS_BAR_ITEM_RIGHT_OFFSET, SAGE_NO_MARGIN);
    layout->setSpacing(SAGE_STATUS_LINK_GAP);
    layout->addWidget(m_statusLabel, SAGE_LAYOUT_STRETCH);
    layout->addWidget(m_errorDetailButton);
}

void SageStatusBarPanel::connectSignals()
{
    connect(&m_controller, &SageDashboardController::statusTextChanged, m_statusLabel, &SageElidedLabel::setText);
    connect(&m_controller, &SageDashboardController::stateChanged, this, &SageStatusBarPanel::onControllerStateChanged);
    connect(m_errorDetailButton, &SageButton::clicked, this, &SageStatusBarPanel::onErrorDetailButtonClicked);
}

void SageStatusBarPanel::updateErrorDetailButton()
{
    m_errorDetailButton->setVisible(!m_controller.isBusy() && !m_controller.errorStatuses().isEmpty());
}
