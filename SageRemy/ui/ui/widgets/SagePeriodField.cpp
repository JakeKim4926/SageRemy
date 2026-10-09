#include "ui/widgets/SagePeriodField.h"

#include "ui/style/SageComboArrowPainter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"

#include <QBrush>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QPainter>
#include <QRect>
#include <QSizePolicy>
#include <qdrawutil.h>

SagePeriodField::SagePeriodField(QWidget* parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QString SagePeriodField::text() const
{
    return m_text;
}

void SagePeriodField::setText(const QString& text)
{
    if (m_text == text) {
        return;
    }
    m_text = text;
    updateGeometry();
    update();
}

bool SagePeriodField::isPopupOpen() const
{
    return m_isPopupOpen;
}

void SagePeriodField::setPopupOpen(bool isPopupOpen)
{
    if (m_isPopupOpen == isPopupOpen) {
        return;
    }
    m_isPopupOpen = isPopupOpen;
    update();
}

QSize SagePeriodField::sizeHint() const
{
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Body));
    const int width = SAGE_EDIT_BORDER_WIDTH + SAGE_PERIOD_FIELD_PAD_X + metrics.horizontalAdvance(m_text) +
                      SAGE_PERIOD_FIELD_ARROW_GAP + SAGE_COMBO_ARROW_BOX_WIDTH + SAGE_PERIOD_FIELD_PAD_X +
                      SAGE_EDIT_BORDER_WIDTH;
    return {width, SAGE_EDIT_HEIGHT};
}

QSize SagePeriodField::minimumSizeHint() const
{
    return sizeHint();
}

void SagePeriodField::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    const QBrush face(SAGE_COLOR_PANEL);
    qDrawPlainRect(&painter, rect(), m_isPopupOpen ? SAGE_COLOR_PRIMARY : SAGE_COLOR_BORDER, SAGE_EDIT_BORDER_WIDTH,
                   &face);

    const int arrowLeft = width() - SAGE_EDIT_BORDER_WIDTH - SAGE_PERIOD_FIELD_PAD_X - SAGE_COMBO_ARROW_BOX_WIDTH;
    const QRect textRect(SAGE_EDIT_BORDER_WIDTH + SAGE_PERIOD_FIELD_PAD_X, SAGE_NO_MARGIN,
                         arrowLeft - SAGE_PERIOD_FIELD_ARROW_GAP - SAGE_EDIT_BORDER_WIDTH - SAGE_PERIOD_FIELD_PAD_X,
                         height());
    painter.setFont(SageFontCatalog::font(SageFontRole::Body));
    painter.setPen(SAGE_COLOR_TEXT);
    painter.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, m_text);

    const int arrowTop = (height() - SAGE_COMBO_ARROW_BOX_HEIGHT) / SAGE_CENTER_DIVISOR;
    SageComboArrowPainter::paint(painter,
                                 QRect(arrowLeft, arrowTop, SAGE_COMBO_ARROW_BOX_WIDTH, SAGE_COMBO_ARROW_BOX_HEIGHT));
}

void SagePeriodField::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        return;
    }
    emit clicked();
}
