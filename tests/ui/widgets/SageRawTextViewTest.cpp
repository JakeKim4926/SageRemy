#include "ui/widgets/SageRawTextView.h"

#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QChar>
#include <QColor>
#include <QFont>
#include <QFrame>
#include <QList>
#include <QMargins>
#include <QObject>
#include <QPalette>
#include <QScrollBar>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFrame>
#include <QTextFrameFormat>
#include <QTextLayout>
#include <QTextLine>
#include <QTextOption>
#include <QtMath>
#include <QtTypes>

class SageRawTextViewTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void isReadOnlySelectableBoxOnPaleSurface();
    void keepsRawTextLineBreaksAtFixedLinePitch();
    void wrapsLongLineAtBoxWidthAtFixedLinePitch();
    void wrapsAtWordBoundaryBeforeBreakingWord();
    void rawTextUsesMonospaceAndNoteTextUsesCaptionFont();
    void heightForWidthFitsWholeDocumentWithoutOwnScrollBar_data();
    void heightForWidthFitsWholeDocumentWithoutOwnScrollBar();
    void centersTextInEachLineLikeCssLineHeight_data();
    void centersTextInEachLineLikeCssLineHeight();
    void keepsPaddingAfterTextChanges();

private:
    static QTextCharFormat firstCharFormat(const SageRawTextView& view);
    static QList<qreal> lineTops(const SageRawTextView& view);
    static void compareLinePitch(const QList<qreal>& tops);
};

void SageRawTextViewTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
    QApplication::setFont(SageFontCatalog::font(SageFontRole::Body));
}

QTextCharFormat SageRawTextViewTest::firstCharFormat(const SageRawTextView& view)
{
    QTextCursor cursor(view.document());
    cursor.movePosition(QTextCursor::NextCharacter);
    return cursor.charFormat();
}

void SageRawTextViewTest::isReadOnlySelectableBoxOnPaleSurface()
{
    SageRawTextView view;
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    QVERIFY(view.isReadOnly());
    QVERIFY(view.textInteractionFlags().testFlag(Qt::TextSelectableByMouse));
    QCOMPARE(view.frameShape(), QFrame::Box);
    QCOMPARE(view.lineWidth(), 1);
    QCOMPARE(view.frameShadow(), QFrame::Plain);
    QCOMPARE(view.frameWidth(), 1);
    QCOMPARE(view.palette().color(QPalette::Base), QColor(248, 246, 241));
    QCOMPARE(view.horizontalScrollBarPolicy(), Qt::ScrollBarAlwaysOff);
    QCOMPARE(view.verticalScrollBarPolicy(), Qt::ScrollBarAlwaysOff);
    QCOMPARE(view.wordWrapMode(), QTextOption::WrapAtWordBoundaryOrAnywhere);
    QCOMPARE(view.minimumHeight(), 72);
}

QList<qreal> SageRawTextViewTest::lineTops(const SageRawTextView& view)
{
    QList<qreal> tops;
    for (QTextBlock block = view.document()->firstBlock(); block.isValid(); block = block.next()) {
        const qreal blockTop = view.document()->documentLayout()->blockBoundingRect(block).top();
        for (int lineIndex = 0; lineIndex < block.layout()->lineCount(); ++lineIndex) {
            tops.append(blockTop + block.layout()->lineAt(lineIndex).y());
        }
    }
    return tops;
}

void SageRawTextViewTest::compareLinePitch(const QList<qreal>& tops)
{
    for (int lineIndex = 1; lineIndex < tops.size(); ++lineIndex) {
        QCOMPARE(tops.at(lineIndex) - tops.at(lineIndex - 1), 18.0);
    }
}

void SageRawTextViewTest::keepsRawTextLineBreaksAtFixedLinePitch()
{
    SageRawTextView view;
    view.resize(400, 200);
    view.setRawText(QStringLiteral("{\"code\": 401,\n  \"message\": \"Unauthorized\"}\nend"));
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    QVERIFY(!view.isShowingNoteText());
    QCOMPARE(view.toPlainText(), QStringLiteral("{\"code\": 401,\n  \"message\": \"Unauthorized\"}\nend"));
    QCOMPARE(view.document()->blockCount(), 3);
    const QList<qreal> tops = lineTops(view);
    QCOMPARE(tops.size(), 3);
    compareLinePitch(tops);
    QCOMPARE(view.document()->size().height(), 8.0 + 18.0 * 3 + 8.0);
}

void SageRawTextViewTest::wrapsLongLineAtBoxWidthAtFixedLinePitch()
{
    SageRawTextView view;
    view.resize(300, 200);
    view.setRawText(QString(300, QChar(u'a')));
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    const int lineCount = view.document()->firstBlock().layout()->lineCount();
    QVERIFY(lineCount > 1);
    compareLinePitch(lineTops(view));
    QCOMPARE(view.document()->size().height(), 8.0 + 18.0 * lineCount + 8.0);
}

void SageRawTextViewTest::wrapsAtWordBoundaryBeforeBreakingWord()
{
    SageRawTextView view;
    view.resize(200, 200);
    view.setRawText(QStringLiteral("alpha beta gamma delta epsilon zeta eta theta iota kappa lambda"));
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    const QTextBlock block = view.document()->firstBlock();
    QVERIFY(block.layout()->lineCount() > 1);
    for (int lineIndex = 1; lineIndex < block.layout()->lineCount(); ++lineIndex) {
        const int lineStart = block.layout()->lineAt(lineIndex).textStart();
        QCOMPARE(block.text().at(lineStart - 1), QChar(u' '));
    }
}

void SageRawTextViewTest::rawTextUsesMonospaceAndNoteTextUsesCaptionFont()
{
    SageRawTextView view;
    view.setRawText(QStringLiteral("{\"code\": 401}"));
    QTextCharFormat format = firstCharFormat(view);
    QCOMPARE(format.font().families(),
             QStringList({QStringLiteral("Menlo"), QStringLiteral("Consolas"), QStringLiteral("D2Coding")}));
    QCOMPARE(format.foreground().color(), QColor(47, 42, 36));
    QVERIFY(!view.isShowingNoteText());

    view.setNoteText(QStringLiteral("서버가 응답 내용을 보내지 않았습니다."));

    QVERIFY(view.isShowingNoteText());
    QCOMPARE(view.toPlainText(), QStringLiteral("서버가 응답 내용을 보내지 않았습니다."));
    format = firstCharFormat(view);
    QCOMPARE(format.font().families(), QStringList({QStringLiteral("Pretendard")}));
    QCOMPARE(format.font().pixelSize(), 12);
    QCOMPARE(format.font().weight(), QFont::Normal);
    QCOMPARE(format.foreground().color(), QColor(122, 112, 100));
}

void SageRawTextViewTest::heightForWidthFitsWholeDocumentWithoutOwnScrollBar_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>("isNoteText");
    QTest::addRow("one raw line") << QStringLiteral("{\"code\": 401}") << false;
    QTest::addRow("300 raw characters") << QString(300, QChar(u'a')) << false;
    QTest::addRow("two note lines")
        << QStringLiteral(
               "서버와 관계없이 SageRemy 안에서 난 오류입니다.\n원인이 된 파일 · 값은 위 「세부」 줄에 있습니다.")
        << true;
}

void SageRawTextViewTest::heightForWidthFitsWholeDocumentWithoutOwnScrollBar()
{
    QFETCH(QString, text);
    QFETCH(bool, isNoteText);
    SageRawTextView view;
    if (isNoteText) {
        view.setNoteText(text);
    } else {
        view.setRawText(text);
    }
    QVERIFY(view.hasHeightForWidth());
    const int expectedHeight = view.heightForWidth(300);
    view.resize(300, expectedHeight);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    const QMargins frameMargins = view.contentsMargins();
    QCOMPARE(expectedHeight, qCeil(view.document()->size().height()) + frameMargins.top() + frameMargins.bottom());
    QCOMPARE(view.verticalScrollBar()->maximum(), 0);
    QVERIFY(!view.verticalScrollBar()->isVisible());
}

void SageRawTextViewTest::centersTextInEachLineLikeCssLineHeight_data()
{
    QTest::addColumn<QString>("rawText");
    QTest::addRow("raw") << QStringLiteral("{\"code\": 401,\n \"message\": \"Unauthorized\"}");
    QTest::addRow("note") << QString();
}

void SageRawTextViewTest::centersTextInEachLineLikeCssLineHeight()
{
    QFETCH(QString, rawText);
    SageRawTextView view;
    view.resize(400, 200);
    if (rawText.isEmpty()) {
        view.setNoteText(QStringLiteral("서버가 응답 내용을 보내지 않았습니다."));
    } else {
        view.setRawText(rawText);
    }
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    const QTextBlock lastBlock = view.document()->lastBlock();
    const QTextLine lastLine = lastBlock.layout()->lineAt(lastBlock.layout()->lineCount() - 1);
    const qreal glyphHeight = lastLine.ascent() + lastLine.descent();
    const qreal halfLeading = (18.0 - glyphHeight) / 2;
    const QList<qreal> tops = lineTops(view);

    QVERIFY2(qAbs(tops.constFirst() - (8.0 + halfLeading)) < 0.5, qPrintable(QString::number(tops.constFirst())));
    QVERIFY2(qAbs(view.document()->size().height() - (tops.constLast() + glyphHeight + halfLeading + 8.0)) < 0.5,
             qPrintable(QString::number(view.document()->size().height())));
}

void SageRawTextViewTest::keepsPaddingAfterTextChanges()
{
    SageRawTextView view;
    view.setRawText(QStringLiteral("first"));
    view.setNoteText(QStringLiteral("second"));

    const QTextFrameFormat frameFormat = view.document()->rootFrame()->frameFormat();
    QCOMPARE(frameFormat.leftMargin(), 10.0);
    QCOMPARE(frameFormat.rightMargin(), 10.0);
    QCOMPARE(frameFormat.topMargin() + frameFormat.bottomMargin(), 16.0);
}

QTEST_MAIN(SageRawTextViewTest)

#include "SageRawTextViewTest.moc"
