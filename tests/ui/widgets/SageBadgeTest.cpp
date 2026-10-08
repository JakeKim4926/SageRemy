#include "ui/widgets/SageBadge.h"

#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"

#include <QApplication>
#include <QColor>
#include <QImage>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QTest>

class SageBadgeTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void drawsVariantFaceAndBorder_data();
    void drawsVariantFaceAndBorder();
    void setVariantRepaintsAndSignals();

private:
    static QImage render(SageBadge& badge);
};

void SageBadgeTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

QImage SageBadgeTest::render(SageBadge& badge)
{
    badge.resize(badge.sizeHint());
    badge.show();
    if (!QTest::qWaitForWindowExposed(&badge)) {
        return {};
    }
    return badge.grab().toImage();
}

void SageBadgeTest::drawsVariantFaceAndBorder_data()
{
    QTest::addColumn<int>("variant");
    QTest::addColumn<QString>("text");
    QTest::addColumn<QColor>("face");
    QTest::addColumn<QColor>("border");

    QTest::newRow("loading") << static_cast<int>(SageBadge::SageBadgeVariant::Loading) << QStringLiteral("불러오는 중")
                             << QColor(247, 242, 234) << QColor(220, 214, 205);
    QTest::newRow("error") << static_cast<int>(SageBadge::SageBadgeVariant::Error) << QStringLiteral("연동 오류")
                           << QColor(253, 246, 244) << QColor(184, 92, 74);
    QTest::newRow("unlinked") << static_cast<int>(SageBadge::SageBadgeVariant::Unlinked) << QStringLiteral("미연동")
                              << QColor(255, 255, 255) << QColor(220, 214, 205);
    QTest::newRow("not-provided") << static_cast<int>(SageBadge::SageBadgeVariant::NotProvided)
                                  << QStringLiteral("미제공") << QColor(255, 255, 255) << QColor(220, 214, 205);
    QTest::newRow("empty-range") << static_cast<int>(SageBadge::SageBadgeVariant::EmptyRange)
                                 << QStringLiteral("범위 없음") << QColor(255, 255, 255) << QColor(220, 214, 205);
}

void SageBadgeTest::drawsVariantFaceAndBorder()
{
    QFETCH(int, variant);
    QFETCH(QString, text);
    QFETCH(QColor, face);
    QFETCH(QColor, border);

    SageBadge badge(static_cast<SageBadge::SageBadgeVariant>(variant));
    badge.setText(text);
    const QImage image = render(badge);

    QCOMPARE(badge.height(), 20);
    QCOMPARE(image.pixelColor(4, 10), face);
    QCOMPARE(image.pixelColor(image.width() / 2, 0), border);
    QCOMPARE(image.pixelColor(image.width() / 2, image.height() - 1), border);
}

void SageBadgeTest::setVariantRepaintsAndSignals()
{
    SageBadge badge(SageBadge::SageBadgeVariant::Loading);
    badge.setText(QStringLiteral("연동 오류"));
    QSignalSpy variantSpy(&badge, &SageBadge::variantChanged);

    badge.setVariant(SageBadge::SageBadgeVariant::Error);
    badge.setVariant(SageBadge::SageBadgeVariant::Error);
    const QImage image = render(badge);

    QCOMPARE(variantSpy.count(), 1);
    QCOMPARE(badge.variant(), SageBadge::SageBadgeVariant::Error);
    QCOMPARE(image.pixelColor(4, 10), QColor(253, 246, 244));
}

QTEST_MAIN(SageBadgeTest)

#include "SageBadgeTest.moc"
