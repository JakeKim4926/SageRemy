#include "ui/panels/SageMallErrorDetailPanel.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageMallStateStyle.h"
#include "ui/widgets/SageBadge.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageRawTextView.h"
#include "ui/widgets/SageWrappedText.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

SageMallErrorDetailPanel::SageMallErrorDetailPanel(QWidget* parent)
    : QWidget(parent)
{
    createWidgets();
    createLayout();
}

void SageMallErrorDetailPanel::showStatus(const SageMallSalesStatusDto& status)
{
    m_mallNameLabel->setText(SageSalesFormatter::mallName(status.m_mall));
    m_errorBadge->setText(SageSalesFormatter::mallErrorLabel(status.m_errorKind));
    m_occurredLabel->setText(
        status.m_errorTime.has_value()
            ? SAGE_UI_ERROR_DETAIL_OCCURRED_FORMAT.arg(SageSalesFormatter::shortDateTimeLabel(*status.m_errorTime))
            : QString());
    m_occurredLabel->setVisible(status.m_errorTime.has_value());

    m_causeText->setText(status.m_errorCause);
    setRowVisible(*m_causeTitleLabel, *m_causeText, !status.m_errorCause.isEmpty());
    m_detailText->setText(status.m_errorDetail);
    setRowVisible(*m_detailTitleLabel, *m_detailText, !status.m_errorDetail.isEmpty());
    m_requestText->setText(status.m_errorRequest);
    setRowVisible(*m_requestTitleLabel, *m_requestText, !status.m_errorRequest.isEmpty());
    m_lastSuccessLabel->setText(
        status.m_lastSuccess.has_value() ? SageSalesFormatter::shortDateTimeLabel(*status.m_lastSuccess) : QString());
    setRowVisible(*m_lastSuccessTitleLabel, *m_lastSuccessLabel, status.m_lastSuccess.has_value());

    const QString serverResponseText = SageSalesFormatter::serverResponseBoxText(status);
    if (SageSalesFormatter::shownServerResponseState(status) == SageMallServerResponseState::Raw) {
        m_serverResponseView->setRawText(serverResponseText);
    } else {
        m_serverResponseView->setNoteText(serverResponseText);
    }
    m_detailScrollArea->verticalScrollBar()->setValue(m_detailScrollArea->verticalScrollBar()->minimum());
}

const SageLabel& SageMallErrorDetailPanel::mallNameLabel() const
{
    return *m_mallNameLabel;
}

const SageBadge& SageMallErrorDetailPanel::errorBadge() const
{
    return *m_errorBadge;
}

const SageLabel& SageMallErrorDetailPanel::occurredLabel() const
{
    return *m_occurredLabel;
}

const SageWrappedText& SageMallErrorDetailPanel::causeText() const
{
    return *m_causeText;
}

const SageWrappedText& SageMallErrorDetailPanel::detailText() const
{
    return *m_detailText;
}

const SageWrappedText& SageMallErrorDetailPanel::requestText() const
{
    return *m_requestText;
}

const SageLabel& SageMallErrorDetailPanel::lastSuccessLabel() const
{
    return *m_lastSuccessLabel;
}

const SageRawTextView& SageMallErrorDetailPanel::serverResponseView() const
{
    return *m_serverResponseView;
}

const QScrollArea& SageMallErrorDetailPanel::detailScrollArea() const
{
    return *m_detailScrollArea;
}

void SageMallErrorDetailPanel::createWidgets()
{
    m_mallNameLabel = new SageLabel(SageLabel::SageLabelVariant::Heading, QString(), this);
    m_mallNameLabel->setFixedHeight(SAGE_ERROR_DETAIL_TITLE_HEIGHT);
    m_errorBadge = new SageBadge(SageMallStateStyle::badgeVariant(SageMallSalesState::Error), this);
    m_occurredLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, QString(), this);
    m_occurredLabel->setFixedHeight(SAGE_ERROR_DETAIL_TITLE_HEIGHT);

    m_detailScrollArea = new QScrollArea(this);
    m_detailScrollArea->setFrameShape(QFrame::NoFrame);
    m_detailScrollArea->setWidgetResizable(true);
    m_detailScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_detailContent = new QWidget(m_detailScrollArea);
    m_detailScrollArea->setWidget(m_detailContent);

    m_causeTitleLabel = addRowLabel(SAGE_UI_ERROR_DETAIL_CAUSE, SAGE_ERROR_DETAIL_CAUSE_LINE_HEIGHT);
    m_causeText = new SageWrappedText(SageWrappedText::SageWrappedTextVariant::Cause, m_detailContent);
    m_detailTitleLabel = addRowLabel(SAGE_UI_ERROR_DETAIL_DETAIL, SAGE_ERROR_DETAIL_LINE_HEIGHT);
    m_detailText = new SageWrappedText(SageWrappedText::SageWrappedTextVariant::Code, m_detailContent);
    m_requestTitleLabel = addRowLabel(SAGE_UI_ERROR_DETAIL_REQUEST, SAGE_ERROR_DETAIL_LINE_HEIGHT);
    m_requestText = new SageWrappedText(SageWrappedText::SageWrappedTextVariant::Code, m_detailContent);
    m_lastSuccessTitleLabel = addRowLabel(SAGE_UI_ERROR_DETAIL_LAST_SUCCESS, SAGE_ERROR_DETAIL_LINE_HEIGHT);
    m_lastSuccessLabel = new SageLabel(SageLabel::SageLabelVariant::MutedCaption, QString(), m_detailContent);
    m_lastSuccessLabel->setFixedHeight(SAGE_ERROR_DETAIL_LINE_HEIGHT);

    m_serverTitleLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption,
                                       SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE, m_detailContent);
    m_serverTitleLabel->setFixedHeight(SAGE_ERROR_DETAIL_SERVER_LABEL_HEIGHT);
    m_serverResponseView = new SageRawTextView(m_detailContent);
}

void SageMallErrorDetailPanel::createLayout()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(SAGE_NO_MARGIN, SAGE_ERROR_DETAIL_PAD_Y, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    layout->setSpacing(SAGE_ERROR_DETAIL_BLOCK_GAP);

    QHBoxLayout* titleLayout = new QHBoxLayout();
    layout->addLayout(titleLayout);
    titleLayout->setContentsMargins(SAGE_ERROR_DETAIL_PAD_X, SAGE_NO_MARGIN, SAGE_ERROR_DETAIL_PAD_X, SAGE_NO_MARGIN);
    titleLayout->setSpacing(SAGE_ERROR_DETAIL_TITLE_GAP);
    titleLayout->addWidget(m_mallNameLabel);
    titleLayout->addWidget(m_errorBadge);
    titleLayout->addStretch(SAGE_LAYOUT_STRETCH);
    titleLayout->addWidget(m_occurredLabel);
    layout->addWidget(m_detailScrollArea, SAGE_LAYOUT_STRETCH);

    QVBoxLayout* contentLayout = new QVBoxLayout(m_detailContent);
    contentLayout->setContentsMargins(SAGE_ERROR_DETAIL_PAD_X, SAGE_NO_MARGIN, SAGE_ERROR_DETAIL_PAD_X,
                                      SAGE_ERROR_DETAIL_PAD_Y);
    contentLayout->setSpacing(SAGE_ERROR_DETAIL_BLOCK_GAP);

    QGridLayout* itemLayout = new QGridLayout();
    contentLayout->addLayout(itemLayout);
    itemLayout->setHorizontalSpacing(SAGE_NO_MARGIN);
    itemLayout->setVerticalSpacing(SAGE_ERROR_DETAIL_ROW_GAP);
    itemLayout->setColumnStretch(static_cast<int>(SageMallErrorDetailPanelGridColumn::Value), SAGE_LAYOUT_STRETCH);
    placeRow(*itemLayout, SageMallErrorDetailPanelGridRow::Cause, *m_causeTitleLabel, *m_causeText);
    placeRow(*itemLayout, SageMallErrorDetailPanelGridRow::Detail, *m_detailTitleLabel, *m_detailText);
    placeRow(*itemLayout, SageMallErrorDetailPanelGridRow::Request, *m_requestTitleLabel, *m_requestText);
    placeRow(*itemLayout, SageMallErrorDetailPanelGridRow::LastSuccess, *m_lastSuccessTitleLabel, *m_lastSuccessLabel);

    QVBoxLayout* serverLayout = new QVBoxLayout();
    contentLayout->addLayout(serverLayout, SAGE_LAYOUT_STRETCH);
    serverLayout->setSpacing(SAGE_ERROR_DETAIL_SERVER_GAP);
    serverLayout->addWidget(m_serverTitleLabel);
    serverLayout->addWidget(m_serverResponseView, SAGE_LAYOUT_STRETCH);
}

SageLabel* SageMallErrorDetailPanel::addRowLabel(const QString& text, int lineHeight)
{
    SageLabel* label = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, text, m_detailContent);
    label->setMinimumWidth(SAGE_ERROR_DETAIL_LABEL_WIDTH);
    label->setFixedHeight(lineHeight);
    return label;
}

void SageMallErrorDetailPanel::placeRow(QGridLayout& layout, SageMallErrorDetailPanelGridRow row, QWidget& label,
                                        QWidget& value)
{
    const int gridRow = static_cast<int>(row);
    layout.addWidget(&label, gridRow, static_cast<int>(SageMallErrorDetailPanelGridColumn::Label), Qt::AlignTop);
    layout.addWidget(&value, gridRow, static_cast<int>(SageMallErrorDetailPanelGridColumn::Value));
}

void SageMallErrorDetailPanel::setRowVisible(QWidget& label, QWidget& value, bool isVisible)
{
    label.setVisible(isVisible);
    value.setVisible(isVisible);
}
