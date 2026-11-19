#include "ui/widgets/SageWrappedText.h"

#include "SageDefine.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"

#include <QChar>
#include <QFontMetrics>
#include <QList>
#include <QPainter>
#include <QRect>
#include <QSizePolicy>
#include <QTextLayout>
#include <QTextLine>
#include <QTextOption>

SageWrappedText::SageWrappedText(SageWrappedTextVariant variant, QWidget* parent)
    : QWidget(parent)
    , m_variant(variant)
{
    QSizePolicy textPolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    textPolicy.setHeightForWidth(true);
    setSizePolicy(textPolicy);
}

SageWrappedText::SageWrappedTextVariant SageWrappedText::variant() const
{
    return m_variant;
}

QString SageWrappedText::text() const
{
    return m_text;
}

void SageWrappedText::setText(const QString& text)
{
    if (m_text == text) {
        return;
    }
    m_text = text;
    updateGeometry();
    update();
}

int SageWrappedText::lineHeight() const
{
    switch (m_variant) {
    case SageWrappedTextVariant::Cause:
        return SAGE_ERROR_DETAIL_CAUSE_LINE_HEIGHT;
    case SageWrappedTextVariant::Code:
        return SAGE_ERROR_DETAIL_LINE_HEIGHT;
    case SageWrappedTextVariant::Hint:
        return SAGE_MALL_CONNECT_HINT_LINE_HEIGHT;
    }
    return SAGE_ERROR_DETAIL_LINE_HEIGHT;
}

QStringList SageWrappedText::lines(int width) const
{
    QStringList wrappedLines;
    if (m_text.isEmpty() || width <= SAGE_NO_MARGIN) {
        return wrappedLines;
    }
    QString layoutText = m_text;
    layoutText.replace(SAGE_WRAPPED_TEXT_LINE_BREAK, QChar::LineSeparator);
    const QFont font = textFont();
    QTextLayout textLayout(layoutText, font);
    QTextOption textOption;
    textOption.setWrapMode(m_variant == SageWrappedTextVariant::Hint ? QTextOption::WordWrap
                                                                     : QTextOption::WrapAtWordBoundaryOrAnywhere);
    textLayout.setTextOption(textOption);
    QList<int> lineStarts;
    textLayout.beginLayout();
    for (QTextLine line = textLayout.createLine(); line.isValid(); line = textLayout.createLine()) {
        line.setLineWidth(width);
        lineStarts.append(line.textStart());
        wrappedLines.append(withoutTrailingSpaces(layoutText.mid(line.textStart(), line.textLength())));
    }
    textLayout.endLayout();

    const std::optional<int> maxLines = maxLineCount();
    if (!maxLines.has_value() || wrappedLines.size() <= *maxLines) {
        return wrappedLines;
    }
    const int lastLineIndex = *maxLines - SAGE_LAST_INDEX_OFFSET;
    QString restText = layoutText.mid(lineStarts.at(lastLineIndex));
    restText.replace(QChar::LineSeparator, QChar::Space);
    wrappedLines = wrappedLines.mid(SAGE_FIRST_INDEX, lastLineIndex);
    wrappedLines.append(QFontMetrics(font).elidedText(restText, Qt::ElideRight, width));
    return wrappedLines;
}

bool SageWrappedText::hasHeightForWidth() const
{
    return true;
}

int SageWrappedText::heightForWidth(int width) const
{
    return static_cast<int>(lines(width).size()) * lineHeight() + verticalPadding() * SAGE_CENTER_DIVISOR;
}

QSize SageWrappedText::sizeHint() const
{
    return {SAGE_NO_MINIMUM_SIZE, heightForWidth(width())};
}

QSize SageWrappedText::minimumSizeHint() const
{
    return {SAGE_NO_MINIMUM_SIZE, lineHeight() + verticalPadding() * SAGE_CENTER_DIVISOR};
}

void SageWrappedText::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setFont(textFont());
    painter.setPen(textColor());
    const QStringList wrappedLines = lines(width());
    int lineTop = verticalPadding();
    for (const QString& line : wrappedLines) {
        painter.drawText(QRect(SAGE_NO_MARGIN, lineTop, width(), lineHeight()),
                         Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, line);
        lineTop += lineHeight();
    }
}

QFont SageWrappedText::textFont() const
{
    switch (m_variant) {
    case SageWrappedTextVariant::Cause:
        return SageFontCatalog::font(SageFontRole::Body);
    case SageWrappedTextVariant::Code:
        return SageFontCatalog::font(SageFontRole::Mono);
    case SageWrappedTextVariant::Hint:
        return SageFontCatalog::font(SageFontRole::Caption);
    }
    return SageFontCatalog::font(SageFontRole::Body);
}

QColor SageWrappedText::textColor() const
{
    switch (m_variant) {
    case SageWrappedTextVariant::Cause:
        return SAGE_COLOR_TEXT;
    case SageWrappedTextVariant::Code:
        return SAGE_COLOR_TEXT_MUTED;
    case SageWrappedTextVariant::Hint:
        return SAGE_COLOR_SECONDARY_TEXT;
    }
    return SAGE_COLOR_TEXT;
}

std::optional<int> SageWrappedText::maxLineCount() const
{
    if (m_variant == SageWrappedTextVariant::Cause) {
        return SAGE_ERROR_DETAIL_CAUSE_MAX_LINES;
    }
    return std::nullopt;
}

int SageWrappedText::verticalPadding() const
{
    return m_variant == SageWrappedTextVariant::Hint ? SAGE_MALL_CONNECT_HINT_PAD_Y : SAGE_NO_MARGIN;
}

QString SageWrappedText::withoutTrailingSpaces(const QString& lineText)
{
    qsizetype textEnd = lineText.size();
    while (textEnd > SAGE_FIRST_INDEX && lineText.at(textEnd - SAGE_LAST_INDEX_OFFSET).isSpace()) {
        --textEnd;
    }
    return lineText.left(textEnd);
}
