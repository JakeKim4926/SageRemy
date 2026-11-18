#include "ui/panels/SageMallErrorDetailPanel.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageMallStateStyle.h"
#include "ui/widgets/SageBadge.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageRawTextView.h"
#include "ui/widgets/SageWrappedText.h"

#include <QGridLayout>
#include <QHBoxLayout>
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

    m_serverResponseView->setRawText(status.m_errorServerResponse, SAGE_UI_ERROR_DETAIL_NO_SERVER_RESPONSE);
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

void SageMallErrorDetailPanel::createWidgets()
{
    m_mallNameLabel = new SageLabel(SageLabel::SageLabelVariant::Heading, QString(), this);
    m_mallNameLabel->setFixedHeight(SAGE_ERROR_DETAIL_TITLE_HEIGHT);
    m_errorBadge = new SageBadge(SageMallStateStyle::badgeVariant(SageMallSalesState::Error), this);
    m_occurredLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, QString(), this);
    m_occurredLabel->setFixedHeight(SAGE_ERROR_DETAIL_TITLE_HEIGHT);

    m_causeTitleLabel = addRowLabel(SAGE_UI_ERROR_DETAIL_CAUSE, SAGE_ERROR_DETAIL_CAUSE_LINE_HEIGHT);
    m_causeText = new SageWrappedText(SageWrappedText::SageWrappedTextVariant::Cause, this);
    m_detailTitleLabel = addRowLabel(SAGE_UI_ERROR_DETAIL_DETAIL, SAGE_ERROR_DETAIL_LINE_HEIGHT);
    m_detailText = new SageWrappedText(SageWrappedText::SageWrappedTextVariant::Code, this);
    m_requestTitleLabel = addRowLabel(SAGE_UI_ERROR_DETAIL_REQUEST, SAGE_ERROR_DETAIL_LINE_HEIGHT);
    m_requestText = new SageWrappedText(SageWrappedText::SageWrappedTextVariant::Code, this);
    m_lastSuccessTitleLabel = addRowLabel(SAGE_UI_ERROR_DETAIL_LAST_SUCCESS, SAGE_ERROR_DETAIL_LINE_HEIGHT);
    m_lastSuccessLabel = new SageLabel(SageLabel::SageLabelVariant::MutedCaption, QString(), this);
    m_lastSuccessLabel->setFixedHeight(SAGE_ERROR_DETAIL_LINE_HEIGHT);

    m_serverTitleLabel =
        new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE, this);
    m_serverTitleLabel->setFixedHeight(SAGE_ERROR_DETAIL_SERVER_LABEL_HEIGHT);
    m_serverResponseView = new SageRawTextView(this);
}

void SageMallErrorDetailPanel::createLayout()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(SAGE_ERROR_DETAIL_PAD_X, SAGE_ERROR_DETAIL_PAD_Y, SAGE_ERROR_DETAIL_PAD_X,
                               SAGE_ERROR_DETAIL_PAD_Y);
    layout->setSpacing(SAGE_ERROR_DETAIL_BLOCK_GAP);

    QHBoxLayout* titleLayout = new QHBoxLayout();
    layout->addLayout(titleLayout);
    titleLayout->setSpacing(SAGE_ERROR_DETAIL_TITLE_GAP);
    titleLayout->addWidget(m_mallNameLabel);
    titleLayout->addWidget(m_errorBadge);
    titleLayout->addStretch(SAGE_LAYOUT_STRETCH);
    titleLayout->addWidget(m_occurredLabel);

    QGridLayout* itemLayout = new QGridLayout();
    layout->addLayout(itemLayout);
    itemLayout->setHorizontalSpacing(SAGE_NO_MARGIN);
    itemLayout->setVerticalSpacing(SAGE_ERROR_DETAIL_ROW_GAP);
    itemLayout->setColumnStretch(static_cast<int>(SageMallErrorDetailPanelGridColumn::Value), SAGE_LAYOUT_STRETCH);
    placeRow(*itemLayout, SageMallErrorDetailPanelGridRow::Cause, *m_causeTitleLabel, *m_causeText);
    placeRow(*itemLayout, SageMallErrorDetailPanelGridRow::Detail, *m_detailTitleLabel, *m_detailText);
    placeRow(*itemLayout, SageMallErrorDetailPanelGridRow::Request, *m_requestTitleLabel, *m_requestText);
    placeRow(*itemLayout, SageMallErrorDetailPanelGridRow::LastSuccess, *m_lastSuccessTitleLabel, *m_lastSuccessLabel);

    QVBoxLayout* serverLayout = new QVBoxLayout();
    layout->addLayout(serverLayout, SAGE_LAYOUT_STRETCH);
    serverLayout->setSpacing(SAGE_ERROR_DETAIL_SERVER_GAP);
    serverLayout->addWidget(m_serverTitleLabel);
    serverLayout->addWidget(m_serverResponseView, SAGE_LAYOUT_STRETCH);
}

SageLabel* SageMallErrorDetailPanel::addRowLabel(const QString& text, int lineHeight)
{
    SageLabel* label = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, text, this);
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
