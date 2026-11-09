#include "ui/panels/SageHeaderPanel.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageBadge.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageLabel.h"

#include <QApplication>
#include <QColor>
#include <QImage>
#include <QList>
#include <QObject>
#include <QString>
#include <QTest>

class SageHeaderPanelTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void showsOnlyTitleAndCategory();
    void showMetricSetsTitleAndSalesCategory();
    void drawsPanelBottomLineAndEmptyRightSide();

private:
    static SageLabel* label(SageHeaderPanel& panel, SageLabel::SageLabelVariant variant);
};

void SageHeaderPanelTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

SageLabel* SageHeaderPanelTest::label(SageHeaderPanel& panel, SageLabel::SageLabelVariant variant)
{
    const QList<SageLabel*> labels = panel.findChildren<SageLabel*>();
    for (SageLabel* candidate : labels) {
        if (candidate->variant() == variant) {
            return candidate;
        }
    }
    return nullptr;
}

void SageHeaderPanelTest::showsOnlyTitleAndCategory()
{
    SageHeaderPanel panel;

    QCOMPARE(panel.findChildren<SageLabel*>().size(), 2);
    QVERIFY(panel.findChildren<SageButton*>().isEmpty());
    QVERIFY(panel.findChildren<SageBadge*>().isEmpty());
}

void SageHeaderPanelTest::showMetricSetsTitleAndSalesCategory()
{
    SageHeaderPanel panel;

    panel.showMetric(SageSalesMetric::Visitors);

    QCOMPARE(label(panel, SageLabel::SageLabelVariant::Title)->text(), QStringLiteral("방문고객수"));
    QCOMPARE(label(panel, SageLabel::SageLabelVariant::SecondaryCaption)->text(), QStringLiteral("매출 분석"));
}

void SageHeaderPanelTest::drawsPanelBottomLineAndEmptyRightSide()
{
    SageHeaderPanel panel;
    panel.resize(1000, panel.sizeHint().height());
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));

    const QImage image = panel.grab().toImage();

    QCOMPARE(panel.height(), 57);
    QCOMPARE(image.pixelColor(5, 5), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(5, 56), QColor(220, 214, 205));
    for (int x = 500; x < 1000; ++x) {
        QCOMPARE(image.pixelColor(x, 28), QColor(255, 255, 255));
    }
}

QTEST_MAIN(SageHeaderPanelTest)

#include "SageHeaderPanelTest.moc"
