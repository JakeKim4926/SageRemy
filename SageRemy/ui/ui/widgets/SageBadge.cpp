#include "ui/widgets/SageBadge.h"

#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageStyleDefine.h"

#include <QPainter>
#include <QSizePolicy>

SageBadge::SageBadge(SageBadgeVariant variant, QWidget* parent)
    : QWidget(parent)
    , m_variant(variant)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

SageBadgeColors SageBadge::variantColors(SageBadgeVariant variant)
{
    switch (variant) {
    case SageBadgeVariant::Neutral:
        return {SAGE_COLOR_LIST_HEADER, SAGE_COLOR_LIST_HEADER_BORDER, SAGE_COLOR_PRIMARY};
    case SageBadgeVariant::Loading:
        return {SAGE_COLOR_ACCENT_SURFACE, SAGE_COLOR_BORDER, SAGE_COLOR_TEXT_MUTED};
    case SageBadgeVariant::Error:
        return {SAGE_COLOR_STATUS_CARD_BG_ERROR, SAGE_COLOR_ERROR, SAGE_COLOR_ERROR};
    case SageBadgeVariant::Unlinked:
    case SageBadgeVariant::NotProvided:
    case SageBadgeVariant::EmptyRange:
        return {SAGE_COLOR_PANEL, SAGE_COLOR_BORDER, SAGE_COLOR_TEXT_MUTED};
    }
    return {SAGE_COLOR_LIST_HEADER, SAGE_COLOR_LIST_HEADER_BORDER, SAGE_COLOR_PRIMARY};
}

SageBadge::SageBadgeVariant SageBadge::variant() const
{
    return m_variant;
}

void SageBadge::setVariant(SageBadgeVariant variant)
{
    if (m_variant == variant) {
        return;
    }
    m_variant = variant;
    update();
    emit variantChanged();
}

QString SageBadge::text() const
{
    return m_text;
}

void SageBadge::setText(const QString& text)
{
    if (m_text == text) {
        return;
    }
    m_text = text;
    updateGeometry();
    update();
}

QSize SageBadge::sizeHint() const
{
    return {SageBadgePainter::badgeWidth(m_text, SAGE_BADGE_PAD_X), SAGE_BADGE_HEIGHT};
}

QSize SageBadge::minimumSizeHint() const
{
    return sizeHint();
}

void SageBadge::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    const double faceHeight = height() - SAGE_BORDER_THICKNESS;
    SageBadgePainter::paint(painter, rect(), m_text, variantColors(m_variant),
                            faceHeight * SAGE_ROUND_RECT_DIAMETER_TO_RADIUS);
}
