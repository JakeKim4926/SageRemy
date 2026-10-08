#include "ui/window/SageMainWindow.h"

#include "SageTestAuth.h"
#include "SageTestDashboardSources.h"
#include "core/auth/SageAuthSession.h"
#include "core/auth/SageUserService.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "ui/dashboard/SageDashboardController.h"
#include "ui/panels/SageDashboardPanel.h"
#include "ui/panels/SageHeaderPanel.h"
#include "ui/panels/SageSidebarPanel.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageLabel.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QColor>
#include <QImage>
#include <QList>
#include <QModelIndex>
#include <QObject>
#include <QPoint>
#include <QSize>
#include <QStatusBar>
#include <QString>
#include <QTest>
#include <QThreadPool>
#include <QTreeView>

class SageMainWindowTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void initialSizeFitsAvailableScreen();
    void minimumSizeIsDesignMinimum();
    void sidebarListsMetricsAndEtc();
    void headerFollowsSelectedMetric();
    void statusBarShowsDashboardStatus();
    void drawsSidebarDividerAndAlignedLines();

private:
    static SageLabel* headerLabel(const SageMainWindow& window, SageLabel::SageLabelVariant variant);

private:
    SageTestUserRepository m_userRepository{};
    SageTestPasswordHasher m_passwordHasher{};
    SageTestMallSettingsRepository m_mallSettings{};
    SageTestMallSalesSource m_mallSource{};
};

void SageMainWindowTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

void SageMainWindowTest::cleanup()
{
    QVERIFY(QThreadPool::globalInstance()->waitForDone(5000));
}

SageLabel* SageMainWindowTest::headerLabel(const SageMainWindow& window, SageLabel::SageLabelVariant variant)
{
    const QList<SageLabel*> labels = window.findChild<SageHeaderPanel*>()->findChildren<SageLabel*>();
    for (SageLabel* label : labels) {
        if (label->variant() == variant) {
            return label;
        }
    }
    return nullptr;
}

void SageMainWindowTest::initialSizeFitsAvailableScreen()
{
    QCOMPARE(SageMainWindow::initialSize(QSize(1920, 1080)), QSize(1440, 860));
    QCOMPARE(SageMainWindow::initialSize(QSize(1440, 847)), QSize(1440, 847));
    QCOMPARE(SageMainWindow::initialSize(QSize(1366, 728)), QSize(1366, 728));
}

void SageMainWindowTest::minimumSizeIsDesignMinimum()
{
    const SageUserService userService(m_userRepository, m_passwordHasher);
    SageAuthSession session;
    SageDashboardController controller(m_mallSource, m_mallSettings);
    SageMainWindow window(userService, session, controller);

    QCOMPARE(window.minimumSize(), QSize(1229, 709));
    window.resize(1000, 600);
    QCOMPARE(window.size(), QSize(1229, 709));
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QCOMPARE(window.size(), QSize(1229, 709));
}

void SageMainWindowTest::sidebarListsMetricsAndEtc()
{
    const SageUserService userService(m_userRepository, m_passwordHasher);
    SageAuthSession session;
    SageDashboardController controller(m_mallSource, m_mallSettings);
    const SageMainWindow window(userService, session, controller);

    const QAbstractItemModel* model = window.findChild<SageSidebarPanel*>()->findChild<QTreeView*>()->model();
    const QModelIndex salesGroup = model->index(0, 0);
    QCOMPARE(salesGroup.data().toString(), QStringLiteral("매출 분석"));
    QCOMPARE(model->index(0, 0, salesGroup).data().toString(), QStringLiteral("총매출"));
    QCOMPARE(model->index(1, 0, salesGroup).data().toString(), QStringLiteral("방문고객수"));
    QCOMPARE(model->index(2, 0, salesGroup).data().toString(), QStringLiteral("상품결제단가"));
    QCOMPARE(model->index(3, 0, salesGroup).data().toString(), QStringLiteral("구매전환율"));
    QCOMPARE(model->index(1, 0).data().toString(), QStringLiteral("기타"));
    QCOMPARE(model->index(0, 0, model->index(1, 0)).data().toString(), QStringLiteral("비밀번호 변경"));
}

void SageMainWindowTest::headerFollowsSelectedMetric()
{
    const SageUserService userService(m_userRepository, m_passwordHasher);
    SageAuthSession session;
    SageDashboardController controller(m_mallSource, m_mallSettings);
    const SageMainWindow window(userService, session, controller);
    QTreeView* tree = window.findChild<SageSidebarPanel*>()->findChild<QTreeView*>();

    QCOMPARE(headerLabel(window, SageLabel::SageLabelVariant::Title)->text(), QStringLiteral("총매출"));
    QCOMPARE(headerLabel(window, SageLabel::SageLabelVariant::SecondaryCaption)->text(), QStringLiteral("매출 분석"));

    tree->setCurrentIndex(tree->model()->index(1, 0, tree->model()->index(0, 0)));

    QCOMPARE(headerLabel(window, SageLabel::SageLabelVariant::Title)->text(), QStringLiteral("방문고객수"));
    QCOMPARE(controller.metric(), SageSalesMetric::Visitors);
}

void SageMainWindowTest::statusBarShowsDashboardStatus()
{
    const SageUserService userService(m_userRepository, m_passwordHasher);
    SageAuthSession session;
    SageDashboardController controller(m_mallSource, m_mallSettings);
    const SageMainWindow window(userService, session, controller);

    const SageLabel* statusLabel = window.statusBar()->findChild<SageLabel*>();
    QCOMPARE(statusLabel->text(), QStringLiteral("처음 데이터를 받는 중 — 0 / 4곳 완료"));
    QVERIFY(!window.statusBar()->isSizeGripEnabled());
    QCOMPARE(window.statusBar()->height(), 24);
    QTRY_VERIFY(!controller.isBusy());
    QCOMPARE(statusLabel->text(), controller.statusText());
    QVERIFY(statusLabel->text().startsWith(QStringLiteral("동기화 완료 4 / 4곳 · ")));
    QCOMPARE(statusLabel->mapTo(&window, QPoint()).x() + statusLabel->indent(), 24);
}

void SageMainWindowTest::drawsSidebarDividerAndAlignedLines()
{
    const SageUserService userService(m_userRepository, m_passwordHasher);
    SageAuthSession session;
    SageDashboardController controller(m_mallSource, m_mallSettings);
    SageMainWindow window(userService, session, controller);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const SageHeaderPanel* header = window.findChild<SageHeaderPanel*>();

    const QImage image = window.grab().toImage();

    QCOMPARE(header->mapTo(&window, QPoint()), QPoint(221, 0));
    QCOMPARE(window.findChild<SageDashboardPanel*>()->mapTo(&window, QPoint()), QPoint(221, 57));
    QCOMPARE(image.pixelColor(220, 400), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(100, 56), QColor(51, 44, 37));
    QCOMPARE(image.pixelColor(600, 56), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(600, 66), QColor(248, 246, 241));
}

QTEST_MAIN(SageMainWindowTest)

#include "SageMainWindowTest.moc"
