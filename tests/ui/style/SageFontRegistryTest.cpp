#include "ui/style/SageFontRegistry.h"

#include "ui/style/SageFontCatalog.h"

#include <QByteArray>
#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QFontMetrics>
#include <QList>
#include <QObject>
#include <QRawFont>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QtEndian>

namespace {

constexpr int SAGE_TEST_OS2_WEIGHT_CLASS_OFFSET = 4;

}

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
    void catalogRolesResolveToRegisteredFontFiles();
    void monoUsesSystemMonospaceFamilies();

private:
    static void compareRole(SageFontRole role, const QString& family, int weight, int pixelSize);
    static void compareResolvedFontFile(SageFontRole role, const QString& family, int weightClass);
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
        SageFontRole::Body,    SageFontRole::BodyStrong, SageFontRole::Title,   SageFontRole::Section,
        SageFontRole::List,    SageFontRole::ListStrong, SageFontRole::Caption, SageFontRole::CaptionStrong,
        SageFontRole::Summary, SageFontRole::Kpi,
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

void SageFontRegistryTest::compareResolvedFontFile(SageFontRole role, const QString& family, int weightClass)
{
    const QFont font = SageFontCatalog::font(role);
    const QByteArray os2Table = QRawFont::fromFont(font).fontTable("OS/2");

    QCOMPARE(QFontInfo(font).family(), family);
    QCOMPARE(static_cast<int>(font.weight()), weightClass);
    QVERIFY(os2Table.size() >= SAGE_TEST_OS2_WEIGHT_CLASS_OFFSET + static_cast<int>(sizeof(quint16)));
    QCOMPARE(static_cast<int>(qFromBigEndian<quint16>(os2Table.constData() + SAGE_TEST_OS2_WEIGHT_CLASS_OFFSET)),
             weightClass);
}

void SageFontRegistryTest::catalogRolesResolveToRegisteredFontFiles()
{
    compareResolvedFontFile(SageFontRole::Body, QStringLiteral("Pretendard"), 400);
    compareResolvedFontFile(SageFontRole::BodyStrong, QStringLiteral("Pretendard"), 600);
    compareResolvedFontFile(SageFontRole::Title, QStringLiteral("Pretendard"), 600);
    compareResolvedFontFile(SageFontRole::Section, QStringLiteral("Pretendard"), 600);
    compareResolvedFontFile(SageFontRole::List, QStringLiteral("Pretendard"), 400);
    compareResolvedFontFile(SageFontRole::ListStrong, QStringLiteral("Pretendard"), 600);
    compareResolvedFontFile(SageFontRole::Caption, QStringLiteral("Pretendard"), 400);
    compareResolvedFontFile(SageFontRole::CaptionStrong, QStringLiteral("Pretendard"), 600);
    compareResolvedFontFile(SageFontRole::Summary, QStringLiteral("Pretendard"), 600);
    compareResolvedFontFile(SageFontRole::Kpi, QStringLiteral("Pretendard"), 600);
    compareResolvedFontFile(SageFontRole::Logo, QStringLiteral("Gmarket Sans TTF"), 700);
}

void SageFontRegistryTest::monoUsesSystemMonospaceFamilies()
{
    const QFont mono = SageFontCatalog::font(SageFontRole::Mono);

    QCOMPARE(mono.families(),
             QStringList({QStringLiteral("Menlo"), QStringLiteral("Consolas"), QStringLiteral("D2Coding")}));
    QCOMPARE(mono.styleHint(), QFont::Monospace);
    QCOMPARE(mono.weight(), QFont::Normal);
    QCOMPARE(mono.pixelSize(), 12);
}

QTEST_MAIN(SageFontRegistryTest)

#include "SageFontRegistryTest.moc"
