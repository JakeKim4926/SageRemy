#include "ui/window/SageMainWindow.h"

#include "SageTestAuth.h"
#include "SageTestDashboardSources.h"
#include "core/auth/SageAuthSession.h"
#include "core/auth/SageUserService.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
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
#include <QChar>
#include <QColor>
#include <QDialog>
#include <QFontMetrics>
#include <QImage>
#include <QLatin1Char>
#include <QList>
#include <QMargins>
#include <QModelIndex>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QStatusBar>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QThreadPool>
#include <QTimer>
#include <QTreeView>
#include <QUrl>

class SageTestMallConnectionChecker final : public ISageMallConnectionChecker
{
public:
    SageMall mall() const override
    {
        return SageMall::Coupang;
    }

    QString title() const override
    {
        return QStringLiteral("test connection");
    }

    QList<SageMallConnectionField> fields() const override
    {
        return {};
    }

    bool hasAuthorizationStep() const override
    {
        return false;
    }

    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override
    {
        Q_UNUSED(values)
        Q_UNUSED(outUrl)
        Q_UNUSED(outError)
        return false;
    }

    bool check(const QStringList& values, QString& outError) const override
    {
        Q_UNUSED(values)
        Q_UNUSED(outError)
        return false;
    }
};

class SageMainWindowTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void fittedClientGeometryKeepsWindowInsideAvailableArea();
    void fittedClientGeometryShrinksFrameOverflowAndCenters();
    void fittedClientGeometryStopsAtMinimumSize();
    void fittedClientGeometryAlignsLeftWhenWidthOverflows();
    void minimumSizeIsDesignMinimum();
    void sidebarListsMetricsAndEtc();
    void mallConnectionOpensWithoutLogin();
    void headerFollowsSelectedMetric();
    void statusBarShowsDashboardStatus();
    void statusBarElidesLongTextWithFullTextToolTip();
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

void SageMainWindowTest::fittedClientGeometryKeepsWindowInsideAvailableArea()
{
    QCOMPARE(
        SageMainWindow::fittedClientGeometry(QRect(100, 50, 1440, 860), QMargins(8, 31, 8, 8), QRect(0, 0, 1920, 1040)),
        QRect(100, 50, 1440, 860));
}

void SageMainWindowTest::fittedClientGeometryShrinksFrameOverflowAndCenters()
{
    QCOMPARE(
        SageMainWindow::fittedClientGeometry(QRect(100, 50, 1440, 860), QMargins(8, 31, 8, 8), QRect(0, 0, 1536, 824)),
        QRect(48, 31, 1440, 785));
    QCOMPARE(
        SageMainWindow::fittedClientGeometry(QRect(0, 28, 1440, 860), QMargins(0, 28, 0, 0), QRect(0, 25, 1440, 875)),
        QRect(0, 53, 1440, 847));
}

void SageMainWindowTest::fittedClientGeometryStopsAtMinimumSize()
{
    QCOMPARE(
        SageMainWindow::fittedClientGeometry(QRect(100, 50, 1440, 860), QMargins(8, 31, 8, 8), QRect(0, 0, 1280, 680)),
        QRect(8, 31, 1264, 709));
}

void SageMainWindowTest::fittedClientGeometryAlignsLeftWhenWidthOverflows()
{
    QCOMPARE(
        SageMainWindow::fittedClientGeometry(QRect(100, 50, 1440, 860), QMargins(8, 31, 8, 8), QRect(0, 0, 1200, 900)),
        QRect(8, 31, 1229, 860));
}

void SageMainWindowTest::minimumSizeIsDesignMinimum()
{
    const SageUserService userService(m_userRepository, m_passwordHasher);
    SageAuthSession session;
    SageDashboardController controller(m_mallSource, m_mallSettings);
    SageMainWindow window(userService, session, controller, {});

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
    const SageMainWindow window(userService, session, controller, {});

    const QAbstractItemModel* model = window.findChild<SageSidebarPanel*>()->findChild<QTreeView*>()->model();
    const QModelIndex salesGroup = model->index(0, 0);
    QCOMPARE(salesGroup.data().toString(), QStringLiteral("매출 분석"));
    QCOMPARE(model->index(0, 0, salesGroup).data().toString(), QStringLiteral("총매출"));
    QCOMPARE(model->index(1, 0, salesGroup).data().toString(), QStringLiteral("방문고객수"));
    QCOMPARE(model->index(2, 0, salesGroup).data().toString(), QStringLiteral("상품결제단가"));
    QCOMPARE(model->index(3, 0, salesGroup).data().toString(), QStringLiteral("구매전환율"));
    QCOMPARE(model->index(1, 0).data().toString(), QStringLiteral("기타"));
    QCOMPARE(model->index(0, 0, model->index(1, 0)).data().toString(), QStringLiteral("비밀번호 변경"));
    QCOMPARE(model->index(1, 0, model->index(1, 0)).data().toString(), QStringLiteral("네이버 연결 확인"));
    QCOMPARE(model->index(2, 0, model->index(1, 0)).data().toString(), QStringLiteral("쿠팡 연결 확인"));
    QCOMPARE(model->index(3, 0, model->index(1, 0)).data().toString(), QStringLiteral("CAFE24 연결 확인"));
}

void SageMainWindowTest::mallConnectionOpensWithoutLogin()
{
    const SageUserService userService(m_userRepository, m_passwordHasher);
    SageAuthSession session;
    SageDashboardController controller(m_mallSource, m_mallSettings);
    const SageTestMallConnectionChecker connectionChecker;
    const SageMainWindow window(userService, session, controller, {&connectionChecker});
    QTreeView* tree = window.findChild<SageSidebarPanel*>()->findChild<QTreeView*>();
    QString openedTitle;
    QTimer::singleShot(0, &window, [&openedTitle]() {
        QDialog* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (dialog != nullptr) {
            openedTitle = dialog->windowTitle();
            dialog->reject();
        }
    });

    tree->setCurrentIndex(tree->model()->index(2, 0, tree->model()->index(1, 0)));

    QVERIFY(!session.isLoggedIn());
    QCOMPARE(openedTitle, QStringLiteral("test connection"));
}

void SageMainWindowTest::headerFollowsSelectedMetric()
{
    const SageUserService userService(m_userRepository, m_passwordHasher);
    SageAuthSession session;
    SageDashboardController controller(m_mallSource, m_mallSettings);
    const SageMainWindow window(userService, session, controller, {});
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
    SageMainWindow window(userService, session, controller, {});
    window.show();

    const SageLabel* statusLabel = window.statusBar()->findChild<SageLabel*>();
    QCOMPARE(statusLabel->text(), QStringLiteral("처음 데이터를 받는 중 — 0 / 4곳 완료"));
    QVERIFY(!window.statusBar()->isSizeGripEnabled());
    QCOMPARE(window.statusBar()->height(), 24);
    QTRY_VERIFY(!controller.isBusy());
    QCOMPARE(statusLabel->text(), controller.statusText());
    QVERIFY(statusLabel->text().startsWith(QStringLiteral("동기화 완료 4 / 4곳 · ")));
    QVERIFY(statusLabel->toolTip().isEmpty());
    QCOMPARE(statusLabel->mapTo(&window, QPoint()).x() + statusLabel->indent(), 24);
    QCOMPARE(statusLabel->mapTo(&window, QPoint(statusLabel->contentsRect().right() + 1, 0)).x(), window.width() - 24);
}

void SageMainWindowTest::statusBarElidesLongTextWithFullTextToolTip()
{
    const SageUserService userService(m_userRepository, m_passwordHasher);
    SageAuthSession session;
    SageTestMallSettingsRepository settings;
    settings.m_filePath = QStringLiteral("/settings/%1.ini").arg(QString(120, QLatin1Char('a')));
    settings.setUnlinkedMalls({SageMall::Coupang});
    SageDashboardController controller(m_mallSource, settings);
    SageMainWindow window(userService, session, controller, {});
    window.resize(1229, 709);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTRY_VERIFY(!controller.isBusy());
    const SageLabel* statusLabel = window.statusBar()->findChild<SageLabel*>();
    const QString fullText = controller.statusText();
    const int textWidth = statusLabel->contentsRect().width() - statusLabel->indent();
    QVERIFY(QFontMetrics(statusLabel->font()).horizontalAdvance(fullText) > textWidth);

    QVERIFY(statusLabel->text().endsWith(QChar(0x2026)));
    QVERIFY(fullText.startsWith(statusLabel->text().chopped(1)));
    QVERIFY(QFontMetrics(statusLabel->font()).horizontalAdvance(statusLabel->text()) <= textWidth);
    QCOMPARE(statusLabel->toolTip(), fullText);

    window.resize(4000, 709);
    QTRY_COMPARE(statusLabel->text(), fullText);
    QVERIFY(statusLabel->toolTip().isEmpty());
}

void SageMainWindowTest::drawsSidebarDividerAndAlignedLines()
{
    const SageUserService userService(m_userRepository, m_passwordHasher);
    SageAuthSession session;
    SageDashboardController controller(m_mallSource, m_mallSettings);
    SageMainWindow window(userService, session, controller, {});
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
