#include "ui/widgets/SageSalesBasisPopup.h"

#include "core/dashboard/SageSalesFormatter.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageCheckBox.h"
#include "ui/widgets/SageLabel.h"

#include <QBrush>
#include <QHideEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QString>
#include <QVBoxLayout>
#include <qdrawutil.h>

SageSalesBasisPopup::SageSalesBasisPopup(QWidget* parent)
    : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint)
{
    setAttribute(Qt::WA_NoMouseReplay);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumWidth(SAGE_BASIS_POPUP_WIDTH);
    createWidgets();
    createLayout();
    connectSignals();
}

void SageSalesBasisPopup::openBasis(SageSalesMetric metric, const SageSalesBasis& basis,
                                    bool isRefundUndeductedNoteVisible)
{
    m_basis = basis;
    const bool isRefundDeductible = SageSalesSummary::isRefundDeductibleMetric(metric);
    const bool isShippingFeeIncludable = SageSalesSummary::isShippingFeeIncludableMetric(metric);
    m_refundCheck->setEnabled(isRefundDeductible);
    m_refundCheck->setChecked(isRefundDeductible && basis.m_isRefundDeducted);
    m_shippingFeeCheck->setEnabled(isShippingFeeIncludable);
    m_shippingFeeCheck->setChecked(isShippingFeeIncludable && basis.m_isShippingFeeIncluded);
    m_shippingFeeNoteLabel->setText(SageSalesFormatter::shippingFeeBasisNote(metric));
    m_refundUndeductedNoteLabel->setVisible(isRefundUndeductedNoteVisible);
    adjustSize();
}

SageCheckBox& SageSalesBasisPopup::refundCheck()
{
    return *m_refundCheck;
}

SageCheckBox& SageSalesBasisPopup::shippingFeeCheck()
{
    return *m_shippingFeeCheck;
}

SageLabel& SageSalesBasisPopup::shippingFeeNoteLabel()
{
    return *m_shippingFeeNoteLabel;
}

SageLabel& SageSalesBasisPopup::refundUndeductedNoteLabel()
{
    return *m_refundUndeductedNoteLabel;
}

void SageSalesBasisPopup::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    const QBrush face(SAGE_COLOR_PANEL);
    qDrawPlainRect(&painter, rect(), SAGE_COLOR_BUTTON_BORDER, SAGE_BORDER_THICKNESS, &face);
}

void SageSalesBasisPopup::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
        return;
    }
    QWidget::keyPressEvent(event);
}

void SageSalesBasisPopup::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    emit closed();
}

void SageSalesBasisPopup::onRefundCheckClicked(bool isChecked)
{
    m_basis.m_isRefundDeducted = isChecked;
    emit basisChanged(m_basis);
}

void SageSalesBasisPopup::onShippingFeeCheckClicked(bool isChecked)
{
    m_basis.m_isShippingFeeIncluded = isChecked;
    emit basisChanged(m_basis);
}

void SageSalesBasisPopup::createWidgets()
{
    m_refundCheck = new SageCheckBox(SageCheckBox::SageCheckBoxVariant::Popup, SAGE_UI_SALES_BASIS_REFUND_OPTION, this);
    m_refundCheck->setFixedHeight(SAGE_BASIS_OPTION_HEIGHT);
    m_refundNoteLabel =
        new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, SAGE_UI_SALES_BASIS_REFUND_NOTE, this);
    m_refundNoteLabel->setFixedHeight(SAGE_BASIS_NOTE_HEIGHT);
    m_refundNoteLabel->setContentsMargins(SAGE_BASIS_NOTE_INDENT, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    m_refundUndeductedNoteLabel =
        new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, SAGE_UI_SALES_BASIS_REFUND_UNDEDUCTED_NOTE, this);
    m_refundUndeductedNoteLabel->setWordWrap(true);
    m_refundUndeductedNoteLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_refundUndeductedNoteLabel->setFixedHeight(SAGE_BASIS_UNDEDUCTED_NOTE_GAP +
                                                SAGE_BASIS_NOTE_HEIGHT * SAGE_BASIS_UNDEDUCTED_NOTE_LINE_COUNT);
    m_refundUndeductedNoteLabel->setContentsMargins(SAGE_BASIS_NOTE_INDENT, SAGE_BASIS_UNDEDUCTED_NOTE_GAP,
                                                    SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    m_refundUndeductedNoteLabel->hide();
    m_shippingFeeCheck =
        new SageCheckBox(SageCheckBox::SageCheckBoxVariant::Popup, SAGE_UI_SALES_BASIS_SHIPPING_FEE_OPTION, this);
    m_shippingFeeCheck->setFixedHeight(SAGE_BASIS_OPTION_HEIGHT);
    m_shippingFeeNoteLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, QString(), this);
    m_shippingFeeNoteLabel->setFixedHeight(SAGE_BASIS_NOTE_HEIGHT);
    m_shippingFeeNoteLabel->setContentsMargins(SAGE_BASIS_NOTE_INDENT, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
}

void SageSalesBasisPopup::createLayout()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(
        SAGE_BORDER_THICKNESS + SAGE_POPUP_PADDING, SAGE_BORDER_THICKNESS + SAGE_BASIS_POPUP_PAD_TOP,
        SAGE_BORDER_THICKNESS + SAGE_POPUP_PADDING, SAGE_BORDER_THICKNESS + SAGE_BASIS_POPUP_PAD_BOTTOM);
    layout->setSpacing(SAGE_NO_MARGIN);
    layout->addWidget(m_refundCheck);
    layout->addWidget(m_refundNoteLabel);
    layout->addWidget(m_refundUndeductedNoteLabel);
    layout->addSpacing(SAGE_BASIS_OPTION_GAP);
    layout->addWidget(m_shippingFeeCheck);
    layout->addWidget(m_shippingFeeNoteLabel);
}

void SageSalesBasisPopup::connectSignals()
{
    connect(m_refundCheck, &SageCheckBox::clicked, this, &SageSalesBasisPopup::onRefundCheckClicked);
    connect(m_shippingFeeCheck, &SageCheckBox::clicked, this, &SageSalesBasisPopup::onShippingFeeCheckClicked);
}
