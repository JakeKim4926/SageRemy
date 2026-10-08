#include "ui/style/SageFontRegistry.h"

#include "ui/style/SageFontCatalog.h"

#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QFontMetrics>
#include <QList>
#include <QObject>
#include <QString>
#include <QTest>

class SageFontRegistryTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void registersBundledFamilies();
    void pixelSizeConvertsTenthsOfPoint();
    void bodyResolvesToPretendardRegular();
    void bodyStrongResolvesToPretendardSemiBold();
    void titleResolvesToPretendardSemiBold();
    void sectionResolvesToPretendardSemiBold();
    void listResolvesToPretendardRegular();
    void captionResolvesToPretendardRegular();
    void summaryResolvesToPretendardSemiBold();
    void logoResolvesToGmarketSansBold();
    void catalogFontsUseTabularNumbers();

private:
    static void compareRole(SageFontRole role, const QString& family, int weight, int pixelSize);
};

void SageFontRegistryTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
}

void SageFontRegistryTest::registersBundledFamilies()
{
    const QStringList families = QFontDatabase::families();

    QVERIFY(families.contains(QStringLiteral("Pretendard")));
    QVERIFY(families.contains(QStringLiteral("Gmarket Sans TTF")));
}

void SageFontRegistryTest::pixelSizeConvertsTenthsOfPoint()
{
    QCOMPARE(SageFontCatalog::pixelSize(105), 14);
    QCOMPARE(SageFontCatalog::pixelSize(143), 19);
    QCOMPARE(SageFontCatalog::pixelSize(113), 15);
    QCOMPARE(SageFontCatalog::pixelSize(98), 13);
    QCOMPARE(SageFontCatalog::pixelSize(90), 12);
    QCOMPARE(SageFontCatalog::pixelSize(128), 17);
}

void SageFontRegistryTest::compareRole(SageFontRole role, const QString& family, int weight, int pixelSize)
{
    const QFont font = SageFontCatalog::font(role);
    const QFontInfo info(font);

    QCOMPARE(font.pixelSize(), pixelSize);
    QCOMPARE(info.family(), family);
    QCOMPARE(info.weight(), weight);
}

void SageFontRegistryTest::bodyResolvesToPretendardRegular()
{
    compareRole(SageFontRole::Body, QStringLiteral("Pretendard"), 400, 14);
}

void SageFontRegistryTest::bodyStrongResolvesToPretendardSemiBold()
{
    compareRole(SageFontRole::BodyStrong, QStringLiteral("Pretendard"), 600, 14);
}

void SageFontRegistryTest::titleResolvesToPretendardSemiBold()
{
    compareRole(SageFontRole::Title, QStringLiteral("Pretendard"), 600, 19);
}

void SageFontRegistryTest::sectionResolvesToPretendardSemiBold()
{
    compareRole(SageFontRole::Section, QStringLiteral("Pretendard"), 600, 15);
}

void SageFontRegistryTest::listResolvesToPretendardRegular()
{
    compareRole(SageFontRole::List, QStringLiteral("Pretendard"), 400, 13);
}

void SageFontRegistryTest::captionResolvesToPretendardRegular()
{
    compareRole(SageFontRole::Caption, QStringLiteral("Pretendard"), 400, 12);
}

void SageFontRegistryTest::summaryResolvesToPretendardSemiBold()
{
    compareRole(SageFontRole::Summary, QStringLiteral("Pretendard"), 600, 17);
}

void SageFontRegistryTest::logoResolvesToGmarketSansBold()
{
    compareRole(SageFontRole::Logo, QStringLiteral("Gmarket Sans TTF"), 700, 19);
}

void SageFontRegistryTest::catalogFontsUseTabularNumbers()
{
    const QList<SageFontRole> pretendardRoles = {
        SageFontRole::Body,          SageFontRole::BodyStrong, SageFontRole::Title,      SageFontRole::Section,
        SageFontRole::List,          SageFontRole::ListBold,   SageFontRole::ListStrong, SageFontRole::Caption,
        SageFontRole::CaptionStrong, SageFontRole::Summary,    SageFontRole::Kpi,
    };
    for (const SageFontRole role : pretendardRoles) {
        const QFont font = SageFontCatalog::font(role);
        const QFontMetrics metrics(font);
        QCOMPARE(font.featureValue(QFont::Tag("tnum")), 1U);
        QCOMPARE(metrics.horizontalAdvance(QStringLiteral("1111111111")),
                 metrics.horizontalAdvance(QStringLiteral("0000000000")));
        QCOMPARE(metrics.horizontalAdvance(QStringLiteral("1")), metrics.horizontalAdvance(QStringLiteral("0")));
    }
    QCOMPARE(SageFontCatalog::font(SageFontRole::Logo).featureValue(QFont::Tag("tnum")), 1U);
}

QTEST_MAIN(SageFontRegistryTest)

#include "SageFontRegistryTest.moc"
