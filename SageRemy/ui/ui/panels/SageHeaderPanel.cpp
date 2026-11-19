#include "ui/panels/SageHeaderPanel.h"

#include "SageDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SagePeriodField.h"
#include "ui/widgets/SageSalesBasisPopup.h"
#include "ui/widgets/SageSurface.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QPoint>
#include <QString>
#include <QVBoxLayout>

SageHeaderPanel::SageHeaderPanel(QWidget* parent)
    : QWidget(parent)
{
    createWidgets();
    createLayout();
    connectSignals();
    syncBasisField();
}

void SageHeaderPanel::setSalesBasis(const SageSalesBasis& basis)
{
    m_basis = basis;
    syncBasisField();
}

SagePeriodField& SageHeaderPanel::basisField()
{
    return *m_basisField;
}

SageSalesBasisPopup& SageHeaderPanel::basisPopup()
{
    return *m_basisPopup;
}

void SageHeaderPanel::showMetric(SageSalesMetric metric)
{
    m_metric = metric;
    m_titleLabel->setText(SageSalesFormatter::metricLabel(metric));
    syncBasisField();
}

void SageHeaderPanel::setRefundUndeductedNoteVisible(bool isVisible)
{
    m_isRefundUndeductedNoteVisible = isVisible;
}

void SageHeaderPanel::onBasisFieldClicked()
{
    m_basisPopup->openBasis(m_metric, m_basis, m_isRefundUndeductedNoteVisible);
    m_basisPopup->move(m_basisField->mapToGlobal(QPoint(SAGE_NO_MARGIN, m_basisField->height() + SAGE_POPUP_OFFSET)));
    m_basisField->setPopupOpen(true);
    m_basisPopup->show();
    m_basisPopup->setFocus();
}

void SageHeaderPanel::onBasisPopupBasisChanged(const SageSalesBasis& basis)
{
    m_basis = basis;
    syncBasisField();
    emit salesBasisChanged(basis);
}

void SageHeaderPanel::onBasisPopupClosed()
{
    m_basisField->setPopupOpen(false);
}

void SageHeaderPanel::createWidgets()
{
    m_surface = new SageSurface(SageSurface::SageSurfaceVariant::Panel, this);
    m_row = new QWidget(m_surface);
    m_row->setFixedHeight(SAGE_HEADER_HEIGHT);

    m_titleLabel = new SageLabel(SageLabel::SageLabelVariant::Title, QString(), m_row);
    m_categoryLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, SAGE_UI_SALES_ANALYSIS, m_row);
    m_categoryLabel->setMinimumWidth(SAGE_HEADER_CATEGORY_WIDTH);
    m_basisField = new SagePeriodField(m_row);
    m_basisPopup = new SageSalesBasisPopup(this);

    m_bottomLine = new QFrame(m_surface);
    m_bottomLine->setFrameShape(QFrame::HLine);
    m_bottomLine->setFixedHeight(SAGE_BORDER_THICKNESS);
}

void SageHeaderPanel::createLayout()
{
    QVBoxLayout* panelLayout = new QVBoxLayout(this);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->addWidget(m_surface);

    QVBoxLayout* surfaceLayout = new QVBoxLayout(m_surface);
    surfaceLayout->setContentsMargins(0, 0, 0, 0);
    surfaceLayout->setSpacing(0);
    surfaceLayout->addWidget(m_row);
    surfaceLayout->addWidget(m_bottomLine);

    QHBoxLayout* rowLayout = new QHBoxLayout(m_row);
    rowLayout->setContentsMargins(SAGE_CONTENT_PAD_X, 0, SAGE_CONTENT_PAD_X, 0);
    rowLayout->setSpacing(0);
    rowLayout->addWidget(m_titleLabel);
    rowLayout->addSpacing(SAGE_HEADER_TITLE_GAP);
    rowLayout->addWidget(m_categoryLabel);
    rowLayout->addSpacing(SAGE_HEADER_BASIS_GAP);
    rowLayout->addWidget(m_basisField);
    rowLayout->addStretch();
}

void SageHeaderPanel::connectSignals()
{
    connect(m_basisField, &SagePeriodField::clicked, this, &SageHeaderPanel::onBasisFieldClicked);
    connect(m_basisPopup, &SageSalesBasisPopup::basisChanged, this, &SageHeaderPanel::onBasisPopupBasisChanged);
    connect(m_basisPopup, &SageSalesBasisPopup::closed, this, &SageHeaderPanel::onBasisPopupClosed);
}

void SageHeaderPanel::syncBasisField()
{
    m_basisField->setText(SageSalesFormatter::salesBasisLabel(m_metric, m_basis));
    m_basisField->setVisible(SageSalesSummary::isRefundDeductibleMetric(m_metric) ||
                             SageSalesSummary::isShippingFeeIncludableMetric(m_metric));
}
