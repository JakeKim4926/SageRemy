#include "ui/panels/SageHeaderPanel.h"

#include "SageDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageSurface.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QString>
#include <QVBoxLayout>

SageHeaderPanel::SageHeaderPanel(QWidget* parent)
    : QWidget(parent)
{
    createWidgets();
    createLayout();
}

void SageHeaderPanel::showMetric(SageSalesMetric metric)
{
    m_titleLabel->setText(SageSalesFormatter::metricLabel(metric));
}

void SageHeaderPanel::createWidgets()
{
    m_surface = new SageSurface(SageSurface::SageSurfaceVariant::Panel, this);
    m_row = new QWidget(m_surface);
    m_row->setFixedHeight(SAGE_HEADER_HEIGHT);

    m_titleLabel = new SageLabel(SageLabel::SageLabelVariant::Title, QString(), m_row);
    m_categoryLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, SAGE_UI_SALES_ANALYSIS, m_row);
    m_categoryLabel->setMinimumWidth(SAGE_HEADER_CATEGORY_WIDTH);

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
    rowLayout->addStretch();
}
