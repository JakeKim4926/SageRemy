#include "ui/widgets/SageRawTextView.h"

#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageStyleDefine.h"

#include <QFont>
#include <QFontMetricsF>
#include <QFrame>
#include <QMargins>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFrame>
#include <QTextFrameFormat>
#include <QTextOption>
#include <QtMath>

#include <algorithm>

SageRawTextView::SageRawTextView(QWidget* parent)
    : QTextEdit(parent)
{
    setReadOnly(true);
    setAcceptRichText(false);
    setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    setFrameShape(QFrame::Box);
    setFrameShadow(QFrame::Plain);
    setLineWidth(SAGE_BORDER_THICKNESS);
    setLineWrapMode(QTextEdit::WidgetWidth);
    setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setMinimumHeight(SAGE_RAW_TEXT_MIN_HEIGHT);
    applyTextFormat(*document(), m_isShowingNoteText);
}

bool SageRawTextView::isShowingNoteText() const
{
    return m_isShowingNoteText;
}

void SageRawTextView::setRawText(const QString& rawText)
{
    showText(rawText, false);
}

void SageRawTextView::setNoteText(const QString& noteText)
{
    showText(noteText, true);
}

bool SageRawTextView::hasHeightForWidth() const
{
    return true;
}

int SageRawTextView::heightForWidth(int width) const
{
    const QMargins frameMargins = contentsMargins();
    QTextDocument measureDocument;
    measureDocument.setDefaultFont(document()->defaultFont());
    measureDocument.setDefaultTextOption(document()->defaultTextOption());
    measureDocument.setPlainText(toPlainText());
    applyTextFormat(measureDocument, m_isShowingNoteText);
    measureDocument.setTextWidth(width - frameMargins.left() - frameMargins.right());
    return qCeil(measureDocument.size().height()) + frameMargins.top() + frameMargins.bottom();
}

void SageRawTextView::showText(const QString& text, bool isNoteText)
{
    m_isShowingNoteText = isNoteText;
    setPlainText(text);
    applyTextFormat(*document(), m_isShowingNoteText);
    updateGeometry();
}

void SageRawTextView::applyTextFormat(QTextDocument& document, bool isNoteText)
{
    const QFont textFont = SageFontCatalog::font(isNoteText ? SageFontRole::Caption : SageFontRole::Mono);
    const qreal baselineShift = centeredBaselineShift(textFont);
    QTextFrameFormat frameFormat = document.rootFrame()->frameFormat();
    frameFormat.setLeftMargin(SAGE_RAW_TEXT_PAD_X);
    frameFormat.setRightMargin(SAGE_RAW_TEXT_PAD_X);
    frameFormat.setTopMargin(SAGE_RAW_TEXT_PAD_Y + baselineShift);
    frameFormat.setBottomMargin(SAGE_RAW_TEXT_PAD_Y - baselineShift);
    document.rootFrame()->setFrameFormat(frameFormat);

    QTextBlockFormat blockFormat;
    blockFormat.setLineHeight(SAGE_RAW_TEXT_LINE_HEIGHT, QTextBlockFormat::FixedHeight);
    QTextCharFormat charFormat;
    charFormat.setFont(textFont);
    charFormat.setForeground(isNoteText ? SAGE_COLOR_SECONDARY_TEXT : SAGE_COLOR_TEXT);
    QTextCursor cursor(&document);
    cursor.select(QTextCursor::Document);
    cursor.mergeBlockFormat(blockFormat);
    cursor.mergeCharFormat(charFormat);
}

qreal SageRawTextView::centeredBaselineShift(const QFont& textFont)
{
    const QFontMetricsF metrics(textFont);
    const qreal centeredBaseline =
        (SAGE_RAW_TEXT_LINE_HEIGHT - metrics.height()) / SAGE_CENTER_DIVISOR + metrics.ascent();
    const qreal qtBaseline = SAGE_RAW_TEXT_LINE_HEIGHT * SAGE_QT_FIXED_LINE_BASELINE_RATIO -
                             std::max(metrics.leading(), static_cast<qreal>(SAGE_NO_MARGIN));
    return centeredBaseline - qtBaseline;
}
