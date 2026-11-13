#include "ui/widgets/SageFilterPillBar.h"

#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"

#include <QApplication>
#include <QColor>
#include <QFontMetrics>
#include <QImage>
#include <QObject>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTest>

class SageFilterPillBarTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void pillWidthIsTextPlusPaddingAndBorder();
    void pillBorderReachesOutermostColumns();

private:
    static QStringList periodLabels();
    static bool columnIsBackground(const QImage& image, int column);
};

void SageFilterPillBarTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

QStringList SageFilterPillBarTest::periodLabels()
{
    return {QStringLiteral("오늘"), QStringLiteral("최근 7일"), QStringLiteral("최근 30일"),
            QStringLiteral("직접 지정")};
}

void SageFilterPillBarTest::pillWidthIsTextPlusPaddingAndBorder()
{
    SageFilterPillBar pillBar;
    pillBar.setLabels(periodLabels());

    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    int expectedWidth = 0;
    const QStringList labels = periodLabels();
    for (const QString& label : labels) {
        expectedWidth += metrics.horizontalAdvance(label) + 12 * 2 + 1 * 2;
    }
    expectedWidth += 8 * 3;
    QCOMPARE(pillBar.sizeHint(), QSize(expectedWidth, 28));
}

bool SageFilterPillBarTest::columnIsBackground(const QImage& image, int column)
{
    for (int y = 0; y < image.height(); ++y) {
        if (image.pixelColor(column, y) != QColor(248, 246, 241)) {
            return false;
        }
    }
    return true;
}

void SageFilterPillBarTest::pillBorderReachesOutermostColumns()
{
    SageFilterPillBar pillBar;
    pillBar.setLabels(periodLabels());
    pillBar.resize(pillBar.sizeHint());

    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    const int firstWidth = metrics.horizontalAdvance(periodLabels().at(0)) + 26;
    const int secondLeft = firstWidth + 8;
    const QImage image = pillBar.grab().toImage();

    QVERIFY(!columnIsBackground(image, 0));
    QVERIFY(!columnIsBackground(image, firstWidth - 1));
    QVERIFY(columnIsBackground(image, firstWidth));
    QVERIFY(columnIsBackground(image, secondLeft - 1));
    QVERIFY(!columnIsBackground(image, secondLeft));
    QVERIFY(!columnIsBackground(image, image.width() - 1));
}

QTEST_MAIN(SageFilterPillBarTest)

#include "SageFilterPillBarTest.moc"
