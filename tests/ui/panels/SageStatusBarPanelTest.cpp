#include "ui/panels/SageStatusBarPanel.h"

#include "SageTestDashboardSources.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "ui/dashboard/SageDashboardController.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageElidedLabel.h"

#include <QApplication>
#include <QChar>
#include <QColor>
#include <QDate>
#include <QDateTime>
#include <QFont>
#include <QFontMetrics>
#include <QImage>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QTest>
#include <QThreadPool>
#include <QTime>

namespace {

const QDateTime SAGE_TEST_NOW(QDate(2026, 10, 7), QTime(14, 32), kstTimeZone());

SageSalesPeriodRange monthRange()
{
    return SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7));
}

}

class SageStatusBarPanelTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void errorLinkShowsOnlyAfterRequestsEndWithErrorMall();
    void errorLinkStaysHiddenWithoutErrorMall();
    void errorLinkRequestsFirstErrorMall();
    void errorDetailButtonIsUnderlinedPrimaryCaption();
    void statusTextElidesWhileErrorLinkStaysWhole();

private:
    SageTestMallSalesStore m_mallSalesStore{};
    QThreadPool m_mallRequestPool{};
};

void SageStatusBarPanelTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
    QApplication::setFont(SageFontCatalog::font(SageFontRole::Body));
    m_mallRequestPool.setMaxThreadCount(8);
}

void SageStatusBarPanelTest::cleanup()
{
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageStatusBarPanelTest::errorLinkShowsOnlyAfterRequestsEndWithErrorMall()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    controller.setFixedNow(SAGE_TEST_NOW);
    SageStatusBarPanel panel(controller);
    panel.resize(1200, 24);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));

    controller.start(monthRange());
    QVERIFY(controller.isBusy());
    QVERIFY(panel.errorDetailButton().isHidden());

    QTRY_VERIFY(!controller.isBusy());
    QVERIFY(!panel.errorDetailButton().isHidden());
    QCOMPARE(panel.statusLabel().fullText(), controller.statusText());

    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Succeed);
    controller.refresh(monthRange());
    QVERIFY(panel.errorDetailButton().isHidden());
    QTRY_VERIFY(!controller.isBusy());
    QVERIFY(panel.errorDetailButton().isHidden());
}

void SageStatusBarPanelTest::errorLinkStaysHiddenWithoutErrorMall()
{
    SageTestMallSettingsRepository settings;
    settings.setUnlinkedMalls({SageMall::Kurly});
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageStatusBarPanel panel(controller);

    controller.start(monthRange());
    QTRY_VERIFY(!controller.isBusy());

    QVERIFY(panel.errorDetailButton().isHidden());
}

void SageStatusBarPanelTest::errorLinkRequestsFirstErrorMall()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Coupang, SageTestFetchBehavior::Fail);
    source.setBehavior(SageMall::Kurly, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageStatusBarPanel panel(controller);
    panel.resize(1200, 24);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    controller.start(monthRange());
    QTRY_VERIFY(!controller.isBusy());
    QSignalSpy detailSpy(&panel, &SageStatusBarPanel::errorDetailRequested);

    QTest::mouseClick(&panel.errorDetailButton(), Qt::LeftButton);

    QCOMPARE(detailSpy.count(), 1);
    QCOMPARE(detailSpy.at(0).at(0).value<SageMall>(), SageMall::Coupang);

    panel.errorDetailButton().setFocus();
    QTest::keyClick(&panel.errorDetailButton(), Qt::Key_Space);

    QCOMPARE(detailSpy.count(), 2);
    QCOMPARE(detailSpy.at(1).at(0).value<SageMall>(), SageMall::Coupang);
}

void SageStatusBarPanelTest::errorDetailButtonIsUnderlinedPrimaryCaption()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageStatusBarPanel panel(controller);
    panel.resize(1000, 24);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    controller.start(monthRange());
    QTRY_VERIFY(!controller.isBusy());
    QTRY_VERIFY(panel.errorDetailButton().isVisible());
    SageButton& errorDetailButton = panel.errorDetailButton();
    QFont linkFont = SageFontCatalog::font(SageFontRole::Caption);
    linkFont.setUnderline(true);

    QCOMPARE(errorDetailButton.variant(), SageButton::SageButtonVariant::Link);
    QCOMPARE(errorDetailButton.text(), QStringLiteral("오류 자세히"));
    QCOMPARE(errorDetailButton.focusPolicy(), Qt::StrongFocus);
    QCOMPARE(errorDetailButton.height(), 22);
    QCOMPARE(errorDetailButton.width(),
             QFontMetrics(linkFont).horizontalAdvance(QStringLiteral("오류 자세히")) + 4 + 4);
    const QImage image = errorDetailButton.grab().toImage();
    int primaryInkCount = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            primaryInkCount += image.pixelColor(x, y) == QColor(154, 107, 63) ? 1 : 0;
        }
    }
    QVERIFY(primaryInkCount > 0);
    QCOMPARE(image.pixelColor(1, 1), QColor(248, 246, 241));
}

void SageStatusBarPanelTest::statusTextElidesWhileErrorLinkStaysWhole()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    source.setFailureCause(SageMall::Cafe24, QString(200, QChar(u'가')));
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageStatusBarPanel panel(controller);
    panel.resize(1000, 24);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    controller.start(monthRange());
    QTRY_VERIFY(!controller.isBusy());
    QTRY_VERIFY(!panel.errorDetailButton().isHidden());
    const SageButton& errorLink = panel.errorDetailButton();

    QVERIFY(panel.statusLabel().text().endsWith(QChar(0x2026)));
    QCOMPARE(errorLink.width(), errorLink.sizeHint().width());
    QCOMPARE(errorLink.geometry().right() + 1, panel.width() - 24);
    QCOMPARE(errorLink.geometry().left() - (panel.statusLabel().geometry().right() + 1), 12);
}

QTEST_MAIN(SageStatusBarPanelTest)

#include "SageStatusBarPanelTest.moc"
