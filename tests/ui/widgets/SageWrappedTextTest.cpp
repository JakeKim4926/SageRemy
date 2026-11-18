#include "ui/widgets/SageWrappedText.h"

#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"

#include <QApplication>
#include <QChar>
#include <QFontMetrics>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTest>

class SageWrappedTextTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void lineHeightsMatchDesign();
    void codeWrapsAtSpacesWithinWidth();
    void codeBreaksLongValueAnywhere();
    void codeKeepsLineBreaksAndHasNoLineLimit();
    void causeKeepsAtMostTwoLinesWithEllipsis();
    void heightIsLineCountTimesLineHeight();
    void hintWrapsOnlyAtSpacesWithPaddedLineHeight();
};

void SageWrappedTextTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

void SageWrappedTextTest::lineHeightsMatchDesign()
{
    const SageWrappedText cause(SageWrappedText::SageWrappedTextVariant::Cause);
    const SageWrappedText code(SageWrappedText::SageWrappedTextVariant::Code);

    QCOMPARE(cause.lineHeight(), 20);
    QCOMPARE(code.lineHeight(), 18);
    QVERIFY(cause.hasHeightForWidth());
}

void SageWrappedTextTest::codeWrapsAtSpacesWithinWidth()
{
    SageWrappedText code(SageWrappedText::SageWrappedTextVariant::Code);
    const QString text = QStringLiteral("Key=order_count Expected=42 Received=40 Mall=cafe24");
    code.setText(text);
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Mono));
    const int width = metrics.horizontalAdvance(QStringLiteral("Key=order_count Expected=42")) + 2;

    const QStringList lines = code.lines(width);

    QVERIFY(lines.size() > 1);
    QCOMPARE(lines.constFirst(), QStringLiteral("Key=order_count Expected=42"));
    for (const QString& line : lines) {
        QVERIFY2(metrics.horizontalAdvance(line) <= width + 1, qPrintable(line));
    }
    QCOMPARE(lines.join(QChar(u' ')), text);
}

void SageWrappedTextTest::codeBreaksLongValueAnywhere()
{
    SageWrappedText code(SageWrappedText::SageWrappedTextVariant::Code);
    const QString longValue(120, QChar(u'a'));
    code.setText(longValue);
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Mono));
    const int width = metrics.horizontalAdvance(QString(40, QChar(u'a')));

    const QStringList lines = code.lines(width);

    QVERIFY(lines.size() >= 3);
    for (const QString& line : lines) {
        QVERIFY(metrics.horizontalAdvance(line) <= width + 1);
    }
    QCOMPARE(lines.join(QString()), longValue);
}

void SageWrappedTextTest::codeKeepsLineBreaksAndHasNoLineLimit()
{
    SageWrappedText code(SageWrappedText::SageWrappedTextVariant::Code);
    code.setText(QStringLiteral("File=/settings/sageremy.ini\n  Error=read only\nA\nB"));

    QCOMPARE(code.lines(400),
             QStringList({QStringLiteral("File=/settings/sageremy.ini"), QStringLiteral("  Error=read only"),
                          QStringLiteral("A"), QStringLiteral("B")}));
}

void SageWrappedTextTest::causeKeepsAtMostTwoLinesWithEllipsis()
{
    SageWrappedText cause(SageWrappedText::SageWrappedTextVariant::Cause);
    cause.setText(QStringLiteral("연동 정보를 저장하지 못했습니다. 설정 파일이 읽기 전용이거나 다른 프로그램이 "
                                 "파일을 쓰고 있어 저장할 수 없습니다. 파일 권한을 확인하세요."));
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Body));

    const QStringList lines = cause.lines(160);

    QCOMPARE(lines.size(), 2);
    QVERIFY(lines.constLast().endsWith(QChar(0x2026)));
    QVERIFY(metrics.horizontalAdvance(lines.constLast()) <= 160);
}

void SageWrappedTextTest::heightIsLineCountTimesLineHeight()
{
    SageWrappedText code(SageWrappedText::SageWrappedTextVariant::Code);
    code.setText(QStringLiteral("A\nB\nC"));
    SageWrappedText cause(SageWrappedText::SageWrappedTextVariant::Cause);
    cause.setText(QStringLiteral("인증 만료 (HTTP 401)"));

    QCOMPARE(code.heightForWidth(400), 54);
    QCOMPARE(cause.heightForWidth(400), 20);
}

void SageWrappedTextTest::hintWrapsOnlyAtSpacesWithPaddedLineHeight()
{
    SageWrappedText hint(SageWrappedText::SageWrappedTextVariant::Hint);
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    const QString firstLine = QStringLiteral("인증 후 이동된 주소를");
    const int width = metrics.horizontalAdvance(firstLine) + 2;

    hint.setText(firstLine);
    QCOMPARE(hint.lineHeight(), 18);
    QCOMPARE(hint.heightForWidth(width), 24);
    hint.setText(firstLine + QStringLiteral(" 인증 코드 칸에"));
    QCOMPARE(hint.heightForWidth(width), 42);
    QCOMPARE(hint.lines(width).constFirst(), firstLine);
    hint.setText(firstLine + QStringLiteral(" 인증 코드 칸에 붙여 넣고"));
    QCOMPARE(hint.lines(width).size(), 3);
    QCOMPARE(hint.heightForWidth(width), 60);
    hint.setText(QStringLiteral("가나다라마바사아자차카타파하가나다라마바사아자차카타파하"));
    QCOMPARE(hint.lines(metrics.horizontalAdvance(QStringLiteral("가나다라"))).size(), 1);
}

QTEST_MAIN(SageWrappedTextTest)

#include "SageWrappedTextTest.moc"
