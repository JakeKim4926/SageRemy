#include "ui/widgets/SageElidedLabel.h"

#include "SageTestToolTip.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageLabel.h"

#include <QApplication>
#include <QChar>
#include <QFontMetrics>
#include <QObject>
#include <QString>
#include <QTest>
#include <QTextDocument>
#include <QtGlobal>

class SageElidedLabelTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void elidesRightWithFullTextToolTipWhenNarrow();
    void showsFullTextWithoutToolTipWhenWide();
    void setTextElidesAtCurrentWidth();
    void indentNarrowsTextWidth();
    void showsHtmlAsTextInLabelAndToolTip();

private:
    static int textWidth(const SageElidedLabel& label);
};

void SageElidedLabelTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

int SageElidedLabelTest::textWidth(const SageElidedLabel& label)
{
    return label.contentsRect().width() - qMax(label.indent(), 0);
}

void SageElidedLabelTest::elidesRightWithFullTextToolTipWhenNarrow()
{
    const QString fullText = QStringLiteral("동기화 완료 3 / 4곳 · 미연동 1곳 — sageremy.ini에 연동 정보 필요");
    SageElidedLabel label(SageLabel::SageLabelVariant::Hint, fullText);
    label.resize(120, 24);
    label.show();
    QVERIFY(QTest::qWaitForWindowExposed(&label));

    QVERIFY(label.text().endsWith(QChar(0x2026)));
    QVERIFY(fullText.startsWith(label.text().chopped(1)));
    QVERIFY(QFontMetrics(label.font()).horizontalAdvance(label.text()) <= textWidth(label));
    QCOMPARE(SageTestToolTip::shownText(label.toolTip()), fullText);
    QCOMPARE(label.fullText(), fullText);
}

void SageElidedLabelTest::showsFullTextWithoutToolTipWhenWide()
{
    const QString fullText = QStringLiteral("동기화 완료 3 / 4곳 · 미연동 1곳 — sageremy.ini에 연동 정보 필요");
    SageElidedLabel label(SageLabel::SageLabelVariant::Hint, fullText);
    label.resize(120, 24);
    label.show();
    QVERIFY(QTest::qWaitForWindowExposed(&label));

    label.resize(2000, 24);

    QCOMPARE(label.text(), fullText);
    QVERIFY(label.toolTip().isEmpty());
}

void SageElidedLabelTest::setTextElidesAtCurrentWidth()
{
    SageElidedLabel label(SageLabel::SageLabelVariant::Hint, QStringLiteral("짧은 문장"));
    label.resize(120, 24);
    label.show();
    QVERIFY(QTest::qWaitForWindowExposed(&label));
    QCOMPARE(label.text(), QStringLiteral("짧은 문장"));
    QVERIFY(label.toolTip().isEmpty());

    const QString longText = QStringLiteral("처음 데이터를 받는 중 — 0 / 4곳 완료 · 마지막 동기화 없음");
    label.setText(longText);

    QVERIFY(label.text().endsWith(QChar(0x2026)));
    QCOMPARE(SageTestToolTip::shownText(label.toolTip()), longText);
    QCOMPARE(label.fullText(), longText);

    label.setText(QStringLiteral("짧은 문장"));

    QCOMPARE(label.text(), QStringLiteral("짧은 문장"));
    QVERIFY(label.toolTip().isEmpty());
}

void SageElidedLabelTest::indentNarrowsTextWidth()
{
    const QString fullText = QStringLiteral("동기화 완료 4 / 4곳");
    SageElidedLabel label(SageLabel::SageLabelVariant::Hint, fullText);
    label.ensurePolished();
    const int fullWidth = QFontMetrics(label.font()).horizontalAdvance(fullText);
    label.resize(fullWidth + 4, 24);
    label.show();
    QVERIFY(QTest::qWaitForWindowExposed(&label));
    QCOMPARE(label.text(), fullText);

    label.setIndent(22);
    label.setText(fullText);

    QVERIFY(label.text().endsWith(QChar(0x2026)));
    QVERIFY(QFontMetrics(label.font()).horizontalAdvance(label.text()) <= textWidth(label));
    QCOMPARE(SageTestToolTip::shownText(label.toolTip()), fullText);
}

void SageElidedLabelTest::showsHtmlAsTextInLabelAndToolTip()
{
    const QString fullText =
        QStringLiteral("CAFE24 연동 오류 — 연결 실패 (HTTP 502) · 서버 응답: <html><body>502</body></html>");
    SageElidedLabel label(SageLabel::SageLabelVariant::Hint, fullText);
    label.resize(2000, 24);
    label.show();
    QVERIFY(QTest::qWaitForWindowExposed(&label));

    QCOMPARE(label.textFormat(), Qt::PlainText);
    QCOMPARE(label.text(), fullText);

    label.resize(120, 24);

    QVERIFY(label.text().endsWith(QChar(0x2026)));
    QVERIFY(Qt::mightBeRichText(label.toolTip()));
    QCOMPARE(SageTestToolTip::shownText(label.toolTip()), fullText);
}

QTEST_MAIN(SageElidedLabelTest)

#include "SageElidedLabelTest.moc"
