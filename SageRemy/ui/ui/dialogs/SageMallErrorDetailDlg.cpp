#include "ui/dialogs/SageMallErrorDetailDlg.h"

#include "SageDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "ui/panels/SageMallErrorDetailPanel.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageElidedLabel.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageMallErrorList.h"
#include "ui/widgets/SageSurface.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <optional>
#include <utility>

SageMallErrorDetailDlg::SageMallErrorDetailDlg(const QList<SageMallSalesStatusDto>& errorStatuses,
                                               SageMall selectedMall, const QString& periodText,
                                               const QDateTime& syncTime, QWidget* parent)
    : SageFramelessDlg(captionTitle(errorStatuses), parent)
    , m_errorStatuses(errorStatuses)
    , m_periodText(periodText)
    , m_syncTime(syncTime)
{
    createWidgets();
    createLayout();
    connectSignals();
    m_errorList->setErrorStatuses(m_errorStatuses);
    m_errorList->setCurrentMall(selectedMall);
    const std::optional<SageMall> currentMall = m_errorList->currentMall();
    if (currentMall.has_value()) {
        showErrorStatus(*currentMall);
    }
    setFixedSize(SAGE_ERROR_DETAIL_DLG_WIDTH, SAGE_ERROR_DETAIL_DLG_HEIGHT);
}

SageMallErrorList& SageMallErrorDetailDlg::errorList()
{
    return *m_errorList;
}

const SageMallErrorDetailPanel& SageMallErrorDetailDlg::detailPanel() const
{
    return *m_detailPanel;
}

SageButton& SageMallErrorDetailDlg::copyButton()
{
    return *m_copyButton;
}

SageButton& SageMallErrorDetailDlg::closeButton()
{
    return *m_closeButton;
}

void SageMallErrorDetailDlg::onErrorListCurrentMallChanged(SageMall mall)
{
    showErrorStatus(mall);
}

void SageMallErrorDetailDlg::onCopyButtonClicked()
{
    QGuiApplication::clipboard()->setText(SageSalesFormatter::errorReportText(m_errorStatuses, m_periodText, m_syncTime,
                                                                              QCoreApplication::applicationVersion()));
    m_copyButton->setText(SAGE_UI_ERROR_DETAIL_COPIED);
    m_copiedFeedbackTimer->start();
}

void SageMallErrorDetailDlg::onCopiedFeedbackTimerTimeout()
{
    m_copyButton->setText(SAGE_UI_ERROR_DETAIL_COPY);
}

void SageMallErrorDetailDlg::createWidgets()
{
    m_errorList = new SageMallErrorList(contentWidget());
    m_errorList->setFixedWidth(SAGE_ERROR_DETAIL_LIST_WIDTH);
    m_detailPanel = new SageMallErrorDetailPanel(contentWidget());

    m_footerDividerSurface = new SageSurface(SageSurface::SageSurfaceVariant::DialogBody, contentWidget());
    m_footerDivider = new QFrame(m_footerDividerSurface);
    m_footerDivider->setFrameShape(QFrame::HLine);
    m_footerDivider->setFixedHeight(SAGE_LIST_GRID_THICKNESS);

    m_footerRow = new QWidget(contentWidget());
    m_footerRow->setFixedHeight(SAGE_ERROR_DETAIL_FOOTER_HEIGHT);
    m_hintLabel = new SageElidedLabel(SageLabel::SageLabelVariant::SecondaryCaption,
                                      SAGE_UI_ERROR_DETAIL_HINT_FORMAT.arg(SAGE_UI_ERROR_DETAIL_COPY), m_footerRow);
    m_copyButton = new SageButton(SAGE_UI_ERROR_DETAIL_COPY, m_footerRow);
    m_copyButton->setMinimumWidth(SAGE_LOGIN_DLG_BTN_WIDTH);
    m_closeButton = new SageButton(SAGE_UI_ERROR_DETAIL_CLOSE, m_footerRow);
    m_closeButton->setVariant(SageButton::SageButtonVariant::Primary);
    m_closeButton->setMinimumWidth(SAGE_LOGIN_DLG_BTN_WIDTH);
    m_closeButton->setDefault(true);

    m_copiedFeedbackTimer = new QTimer(this);
    m_copiedFeedbackTimer->setSingleShot(true);
    m_copiedFeedbackTimer->setInterval(SAGE_ERROR_DETAIL_COPIED_FEEDBACK_MS);
}

void SageMallErrorDetailDlg::createLayout()
{
    QVBoxLayout* layout = new QVBoxLayout(contentWidget());
    layout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    layout->setSpacing(SAGE_NO_MARGIN);

    QHBoxLayout* bodyLayout = new QHBoxLayout();
    layout->addLayout(bodyLayout, SAGE_LAYOUT_STRETCH);
    bodyLayout->setSpacing(SAGE_NO_MARGIN);
    bodyLayout->addWidget(m_errorList);
    bodyLayout->addWidget(m_detailPanel, SAGE_LAYOUT_STRETCH);

    layout->addWidget(m_footerDividerSurface);
    layout->addWidget(m_footerRow);

    QVBoxLayout* dividerLayout = new QVBoxLayout(m_footerDividerSurface);
    dividerLayout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    dividerLayout->addWidget(m_footerDivider);

    QHBoxLayout* footerLayout = new QHBoxLayout(m_footerRow);
    footerLayout->setContentsMargins(SAGE_ERROR_DETAIL_FOOTER_PAD_X, SAGE_NO_MARGIN, SAGE_ERROR_DETAIL_FOOTER_PAD_X,
                                     SAGE_NO_MARGIN);
    footerLayout->setSpacing(SAGE_ERROR_DETAIL_FOOTER_GAP);
    footerLayout->addWidget(m_hintLabel, SAGE_LAYOUT_STRETCH);
    footerLayout->addWidget(m_copyButton);
    footerLayout->addWidget(m_closeButton);
}

void SageMallErrorDetailDlg::connectSignals()
{
    connect(m_errorList, &SageMallErrorList::currentMallChanged, this,
            &SageMallErrorDetailDlg::onErrorListCurrentMallChanged);
    connect(m_copyButton, &SageButton::clicked, this, &SageMallErrorDetailDlg::onCopyButtonClicked);
    connect(m_closeButton, &SageButton::clicked, this, &SageMallErrorDetailDlg::accept);
    connect(m_copiedFeedbackTimer, &QTimer::timeout, this, &SageMallErrorDetailDlg::onCopiedFeedbackTimerTimeout);
}

void SageMallErrorDetailDlg::showErrorStatus(SageMall mall)
{
    for (const SageMallSalesStatusDto& status : std::as_const(m_errorStatuses)) {
        if (status.m_mall == mall) {
            m_detailPanel->showStatus(status);
            return;
        }
    }
}

QString SageMallErrorDetailDlg::captionTitle(const QList<SageMallSalesStatusDto>& errorStatuses)
{
    return SAGE_UI_ERROR_DETAIL_TITLE_FORMAT.arg(SAGE_UI_ERROR_DETAIL_NAME).arg(errorStatuses.size());
}
