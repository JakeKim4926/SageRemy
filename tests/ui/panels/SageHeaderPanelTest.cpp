#include "ui/panels/SageHeaderPanel.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBasis.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageBadge.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageCheckBox.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SagePeriodField.h"
#include "ui/widgets/SageSalesBasisPopup.h"

#include <QApplication>
#include <QColor>
#include <QImage>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QSignalSpy>
#include <QString>
#include <QTest>
#include <QWidget>

class SageHeaderPanelTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void showsTitleCategoryAndBasisButton();
    void showMetricSetsTitleAndSalesCategory();
    void drawsPanelBottomLineAndEmptyRightSide();
    void basisButtonTextFollowsMetric_data();
    void basisButtonTextFollowsMetric();
    void basisButtonSitsAfterCategory();
    void basisPopupOpensBelowButtonLeft();
    void basisPopupShowsRefundUndeductedNoteOnlyWhenSet();
    void openBasisButtonDrawsPrimaryBorder();
    void basisCheckChangesButtonAndKeepsValueAcrossMetrics();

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

void SageHeaderPanelTest::showsTitleCategoryAndBasisButton()
{
    SageHeaderPanel panel;
    const QWidget* row = label(panel, SageLabel::SageLabelVariant::Title)->parentWidget();

    const QList<SageLabel*> rowLabels = row->findChildren<SageLabel*>(QString(), Qt::FindDirectChildrenOnly);
    QCOMPARE(rowLabels.size(), 2);
    QCOMPARE(rowLabels.at(0)->variant(), SageLabel::SageLabelVariant::Title);
    QCOMPARE(rowLabels.at(1)->variant(), SageLabel::SageLabelVariant::SecondaryCaption);
    const QList<SagePeriodField*> rowFields =
        row->findChildren<SagePeriodField*>(QString(), Qt::FindDirectChildrenOnly);
    QCOMPARE(rowFields.size(), 1);
    QCOMPARE(rowFields.at(0), &panel.basisField());
    QCOMPARE(row->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly).size(), 3);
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

void SageHeaderPanelTest::basisButtonTextFollowsMetric_data()
{
    QTest::addColumn<int>("metric");
    QTest::addColumn<bool>("isShown");
    QTest::addColumn<QString>("text");

    QTest::newRow("revenue") << static_cast<int>(SageSalesMetric::Revenue) << true
                             << QStringLiteral("취소·반품 차감 · 배송비 제외");
    QTest::newRow("averageOrderValue") << static_cast<int>(SageSalesMetric::AverageOrderValue) << true
                                       << QStringLiteral("취소·반품 차감");
    QTest::newRow("conversionRate") << static_cast<int>(SageSalesMetric::ConversionRate) << true
                                    << QStringLiteral("취소·반품 차감");
    QTest::newRow("visitors") << static_cast<int>(SageSalesMetric::Visitors) << false
                              << QStringLiteral("취소·반품 차감");
}

void SageHeaderPanelTest::basisButtonTextFollowsMetric()
{
    QFETCH(int, metric);
    QFETCH(bool, isShown);
    QFETCH(QString, text);
    SageHeaderPanel panel;
    panel.resize(1000, panel.sizeHint().height());
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));

    panel.showMetric(static_cast<SageSalesMetric>(metric));

    QCOMPARE(panel.basisField().isVisible(), isShown);
    QCOMPARE(panel.basisField().text(), text);
}

void SageHeaderPanelTest::basisButtonSitsAfterCategory()
{
    SageHeaderPanel panel;
    panel.showMetric(SageSalesMetric::Revenue);
    panel.resize(1000, panel.sizeHint().height());
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    const SageLabel* category = label(panel, SageLabel::SageLabelVariant::SecondaryCaption);
    const SagePeriodField& field = panel.basisField();

    QVERIFY(category->width() >= 80);
    QCOMPARE(field.x(), category->geometry().right() + 1 + 16);
    QCOMPARE(field.height(), 32);
    QCOMPARE(field.y(), 12);
}

void SageHeaderPanelTest::basisPopupOpensBelowButtonLeft()
{
    SageHeaderPanel panel;
    panel.showMetric(SageSalesMetric::Revenue);
    panel.resize(1000, panel.sizeHint().height());
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    SagePeriodField& field = panel.basisField();

    QTest::mouseClick(&field, Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));

    SageSalesBasisPopup& popup = panel.basisPopup();
    QVERIFY(popup.isVisible());
    QCOMPARE(popup.pos(), field.mapToGlobal(QPoint(0, 36)));
    QCOMPARE(popup.width(), 300);
    QVERIFY(field.isPopupOpen());

    QTest::keyClick(&popup, Qt::Key_Escape);
    QVERIFY(!popup.isVisible());
    QVERIFY(!field.isPopupOpen());
}

void SageHeaderPanelTest::basisPopupShowsRefundUndeductedNoteOnlyWhenSet()
{
    SageHeaderPanel panel;
    panel.showMetric(SageSalesMetric::Revenue);
    panel.resize(1000, panel.sizeHint().height());
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));

    QTest::mouseClick(&panel.basisField(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));
    QVERIFY(!panel.basisPopup().refundUndeductedNoteLabel().isVisible());
    panel.basisPopup().close();

    panel.setRefundUndeductedNoteVisible(true);
    QTest::mouseClick(&panel.basisField(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));
    QVERIFY(panel.basisPopup().refundUndeductedNoteLabel().isVisible());
    panel.basisPopup().close();
}

void SageHeaderPanelTest::openBasisButtonDrawsPrimaryBorder()
{
    SageHeaderPanel panel;
    panel.showMetric(SageSalesMetric::Revenue);
    panel.resize(1000, panel.sizeHint().height());
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    SagePeriodField& field = panel.basisField();
    QCOMPARE(field.grab().toImage().pixelColor(0, 16), QColor(220, 214, 205));

    QTest::mouseClick(&field, Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));

    QCOMPARE(field.grab().toImage().pixelColor(0, 16), QColor(154, 107, 63));
    panel.basisPopup().close();
    QCOMPARE(field.grab().toImage().pixelColor(0, 16), QColor(220, 214, 205));
}

void SageHeaderPanelTest::basisCheckChangesButtonAndKeepsValueAcrossMetrics()
{
    SageHeaderPanel panel;
    QSignalSpy changedSpy(&panel, &SageHeaderPanel::salesBasisChanged);
    panel.showMetric(SageSalesMetric::Revenue);
    panel.resize(1000, panel.sizeHint().height());
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    QTest::mouseClick(&panel.basisField(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));

    QTest::mouseClick(&panel.basisPopup().shippingFeeCheck(), Qt::LeftButton, Qt::NoModifier, QPoint(8, 16));

    QCOMPARE(changedSpy.count(), 1);
    QCOMPARE(changedSpy.at(0).at(0).value<SageSalesBasis>().m_isShippingFeeIncluded, true);
    QCOMPARE(panel.basisField().text(), QStringLiteral("취소·반품 차감 · 배송비 포함"));
    panel.basisPopup().close();

    panel.showMetric(SageSalesMetric::AverageOrderValue);
    QCOMPARE(panel.basisField().text(), QStringLiteral("취소·반품 차감"));
    panel.showMetric(SageSalesMetric::Revenue);
    QCOMPARE(panel.basisField().text(), QStringLiteral("취소·반품 차감 · 배송비 포함"));

    SageSalesBasis basis;
    basis.m_isRefundDeducted = false;
    panel.setSalesBasis(basis);
    QCOMPARE(panel.basisField().text(), QStringLiteral("취소·반품 포함 · 배송비 제외"));
    QCOMPARE(changedSpy.count(), 1);
}

QTEST_MAIN(SageHeaderPanelTest)

#include "SageHeaderPanelTest.moc"
