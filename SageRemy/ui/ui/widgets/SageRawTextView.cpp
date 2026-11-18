#include "ui/widgets/SageRawTextView.h"

#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageStyleDefine.h"

#include <QFont>
#include <QFontMetricsF>
#include <QFrame>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFrame>
#include <QTextFrameFormat>
#include <QTextOption>

#include <algorithm>

SageRawTextView::SageRawTextView(QWidget* parent)
    : QTextEdit(parent)
{
    setReadOnly(true);
    setAcceptRichText(false);
    setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    setFrameShape(QFrame::Box);
    setLineWidth(SAGE_BORDER_THICKNESS);
    setLineWrapMode(QTextEdit::WidgetWidth);
    setWordWrapMode(QTextOption::WrapAnywhere);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    applyTextFormat();
}

bool SageRawTextView::isShowingEmptyText() const
{
    return m_isShowingEmptyText;
}

void SageRawTextView::setRawText(const QString& rawText, const QString& emptyText)
{
    m_isShowingEmptyText = rawText.isEmpty();
    setPlainText(m_isShowingEmptyText ? emptyText : rawText);
    applyTextFormat();
}

void SageRawTextView::applyTextFormat()
{
    const QFont textFont = SageFontCatalog::font(m_isShowingEmptyText ? SageFontRole::Body : SageFontRole::Mono);
    const qreal baselineShift = centeredBaselineShift(textFont);
    QTextFrameFormat frameFormat = document()->rootFrame()->frameFormat();
    frameFormat.setLeftMargin(SAGE_RAW_TEXT_PAD_X);
    frameFormat.setRightMargin(SAGE_RAW_TEXT_PAD_X);
    frameFormat.setTopMargin(SAGE_RAW_TEXT_PAD_Y + baselineShift);
    frameFormat.setBottomMargin(SAGE_RAW_TEXT_PAD_Y - baselineShift);
    document()->rootFrame()->setFrameFormat(frameFormat);

    QTextBlockFormat blockFormat;
    blockFormat.setLineHeight(SAGE_RAW_TEXT_LINE_HEIGHT, QTextBlockFormat::FixedHeight);
    QTextCharFormat charFormat;
    charFormat.setFont(textFont);
    charFormat.setForeground(m_isShowingEmptyText ? SAGE_COLOR_SECONDARY_TEXT : SAGE_COLOR_TEXT);
    QTextCursor cursor(document());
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
