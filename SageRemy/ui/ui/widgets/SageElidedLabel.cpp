#include "ui/widgets/SageElidedLabel.h"

#include "SageDefine.h"
#include "ui/style/SageDesignDefine.h"

#include <QFontMetrics>
#include <QLabel>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QString>

#include <algorithm>

SageElidedLabel::SageElidedLabel(SageLabelVariant variant, const QString& text, QWidget* parent)
    : SageLabel(variant, QString(), parent)
{
    setTextFormat(Qt::PlainText);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    setText(text);
}

QString SageElidedLabel::fullText() const
{
    return m_fullText;
}

void SageElidedLabel::setText(const QString& text)
{
    m_fullText = text;
    elideText();
}

void SageElidedLabel::resizeEvent(QResizeEvent* event)
{
    SageLabel::resizeEvent(event);
    elideText();
}

void SageElidedLabel::elideText()
{
    ensurePolished();
    const int textWidth = contentsRect().width() - std::max(indent(), SAGE_NO_MARGIN);
    const QString elidedText = QFontMetrics(font()).elidedText(m_fullText, Qt::ElideRight, textWidth);
    QLabel::setText(elidedText);
    setToolTip(elidedText == m_fullText ? QString() : SAGE_TOOL_TIP_PLAIN_TEXT_FORMAT.arg(m_fullText.toHtmlEscaped()));
}
