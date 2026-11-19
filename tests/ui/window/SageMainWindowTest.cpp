#include "ui/window/SageMainWindow.h"

#include "SageTestDashboardSources.h"
#include "SageTestModalDriver.h"
#include "SageTestToolTip.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "ui/dashboard/SageDashboardController.h"
#include "ui/dialogs/SageMallErrorDetailDlg.h"
#include "ui/panels/SageDashboardPanel.h"
#include "ui/panels/SageHeaderPanel.h"
#include "ui/panels/SageSidebarPanel.h"
#include "ui/panels/SageStatusBarPanel.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageCheckBox.h"
#include "ui/widgets/SageElidedLabel.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageMallErrorList.h"
#include "ui/widgets/SagePeriodField.h"
#include "ui/widgets/SageSalesBasisPopup.h"
#include "ui/widgets/SageSalesKpiStrip.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QChar>
#include <QColor>
#include <QDate>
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

#include <functional>
#include <optional>

class SageTestMallConnectionChecker final : public ISageMallConnectionChecker
{
public:
    explicit SageTestMallConnectionChecker(SageMall mall = SageMall::Coupang)
        : m_mall(mall)
    {
    }

    SageMall mall() const override
    {
        return m_mall;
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

    SageMallSavedConnectionDto savedConnection() const override
    {
        return {};
    }

    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override
    {
        Q_UNUSED(values)
        Q_UNUSED(outUrl)
        Q_UNUSED(outError)
        return false;
    }

    bool check(const QStringList& values, const std::function<bool()>& isCanceled, SageMallProbeFileDto& outProbeFile,
               SageMallCredentialsSaveDto& outCredentialsSave, QString& outError) const override
    {
        Q_UNUSED(values)
        Q_UNUSED(isCanceled)
        Q_UNUSED(outProbeFile)
        Q_UNUSED(outCredentialsSave)
        Q_UNUSED(outError)
        return false;
    }

private:
    SageMall m_mall = SageMall::Coupang;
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
    void mallConnectionOpensCheckerDialog();
    void cafe24ConnectionDialogChangesOrderPlacesWhenClosed();
    void headerFollowsSelectedMetric();
    void headerShowsSavedSalesBasisAtStart();
    void basisCheckInHeaderRecalculatesDashboard();
    void basisPopupShowsRefundUndeductedNoteWhenDashboardHasSuchMall();
    void statusBarShowsDashboardStatus();
    void statusBarElidesLongTextWithFullTextToolTip();
    void statusBarShowsHtmlLikeCauseAsTextWithoutServerResponse();
    void statusBarErrorLinkOpensErrorDetailWithFirstErrorMall();
    void drawsSidebarDividerAndAlignedLines();

private:
    static SageLabel* headerLabel(const SageMainWindow& window, SageLabel::SageLabelVariant variant);

private:
    SageTestMallSettingsRepository m_mallSettings{};
    SageTestMallSalesSource m_mallSource{};
    SageTestMallSalesStore m_mallSalesStore{};
    QThreadPool m_mallRequestPool{};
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
    QVERIFY(m_mallRequestPool.waitForDone(5000));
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
    SageDashboardController controller(m_mallSource, m_mallSettings, m_mallSalesStore, m_mallRequestPool);
    SageMainWindow window(controller, m_mallRequestPool, {});

    QCOMPARE(window.minimumSize(), QSize(1229, 709));
    window.resize(1000, 600);
    QCOMPARE(window.size(), QSize(1229, 709));
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QCOMPARE(window.size(), QSize(1229, 709));
}

void SageMainWindowTest::sidebarListsMetricsAndEtc()
{
    SageDashboardController controller(m_mallSource, m_mallSettings, m_mallSalesStore, m_mallRequestPool);
    const SageMainWindow window(controller, m_mallRequestPool, {});

    const QAbstractItemModel* model = window.findChild<SageSidebarPanel*>()->findChild<QTreeView*>()->model();
    const QModelIndex salesGroup = model->index(0, 0);
    QCOMPARE(salesGroup.data().toString(), QStringLiteral("매출 분석"));
    QCOMPARE(model->index(0, 0, salesGroup).data().toString(), QStringLiteral("총매출"));
    QCOMPARE(model->index(1, 0, salesGroup).data().toString(), QStringLiteral("방문고객수"));
    QCOMPARE(model->index(2, 0, salesGroup).data().toString(), QStringLiteral("상품결제단가"));
    QCOMPARE(model->index(3, 0, salesGroup).data().toString(), QStringLiteral("구매전환율"));
    QCOMPARE(model->index(1, 0).data().toString(), QStringLiteral("기타"));
    QCOMPARE(model->rowCount(model->index(1, 0)), 3);
    QCOMPARE(model->index(0, 0, model->index(1, 0)).data().toString(), QStringLiteral("네이버 연결 확인"));
    QCOMPARE(model->index(1, 0, model->index(1, 0)).data().toString(), QStringLiteral("쿠팡 연결 확인"));
    QCOMPARE(model->index(2, 0, model->index(1, 0)).data().toString(), QStringLiteral("CAFE24 연결 확인"));
}

void SageMainWindowTest::mallConnectionOpensCheckerDialog()
{
    SageDashboardController controller(m_mallSource, m_mallSettings, m_mallSalesStore, m_mallRequestPool);
    const SageTestMallConnectionChecker connectionChecker;
    const SageMainWindow window(controller, m_mallRequestPool, {&connectionChecker});
    QTreeView* tree = window.findChild<SageSidebarPanel*>()->findChild<QTreeView*>();
    QString openedTitle;
    QTimer::singleShot(0, &window, [&openedTitle]() {
        QDialog* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (dialog != nullptr) {
            openedTitle = dialog->windowTitle();
            dialog->reject();
        }
    });

    tree->setCurrentIndex(tree->model()->index(1, 0, tree->model()->index(1, 0)));

    QCOMPARE(openedTitle, QStringLiteral("test connection"));
}

void SageMainWindowTest::cafe24ConnectionDialogChangesOrderPlacesWhenClosed()
{
    m_mallSettings.setCafe24OrderPlaces(SageCafe24OrderPlaces{});
    SageDashboardController controller(m_mallSource, m_mallSettings, m_mallSalesStore, m_mallRequestPool);
    const SageTestMallConnectionChecker connectionChecker(SageMall::Cafe24);
    const SageMainWindow window(controller, m_mallRequestPool, {&connectionChecker});
    QTreeView* tree = window.findChild<SageSidebarPanel*>()->findChild<QTreeView*>();
    int checkBoxCount = 0;
    QTimer::singleShot(0, &window, [&checkBoxCount]() {
        QDialog* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (dialog == nullptr) {
            return;
        }
        const QList<SageCheckBox*> checkBoxes = dialog->findChildren<SageCheckBox*>();
        checkBoxCount = static_cast<int>(checkBoxes.size());
        for (SageCheckBox* checkBox : checkBoxes) {
            if (checkBox->text() == QStringLiteral("쿠팡")) {
                checkBox->click();
            }
        }
        dialog->reject();
    });

    tree->setCurrentIndex(tree->model()->index(2, 0, tree->model()->index(1, 0)));

    QCOMPARE(checkBoxCount, 3);
    QTRY_VERIFY(m_mallSettings.cafe24OrderPlaces().m_isCoupangIncluded);
    QCOMPARE(m_mallSettings.cafe24OrderPlaces().m_isSmartstoreIncluded, false);
    QCOMPARE(m_mallSettings.cafe24OrderPlaces().m_isOtherMarketIncluded, true);
    QVERIFY(m_mallRequestPool.waitForDone(5000));
    m_mallSettings.setCafe24OrderPlaces(SageCafe24OrderPlaces{});
}

void SageMainWindowTest::headerFollowsSelectedMetric()
{
    SageDashboardController controller(m_mallSource, m_mallSettings, m_mallSalesStore, m_mallRequestPool);
    const SageMainWindow window(controller, m_mallRequestPool, {});
    QTreeView* tree = window.findChild<SageSidebarPanel*>()->findChild<QTreeView*>();

    QCOMPARE(headerLabel(window, SageLabel::SageLabelVariant::Title)->text(), QStringLiteral("총매출"));
    QCOMPARE(headerLabel(window, SageLabel::SageLabelVariant::SecondaryCaption)->text(), QStringLiteral("매출 분석"));

    tree->setCurrentIndex(tree->model()->index(1, 0, tree->model()->index(0, 0)));

    QCOMPARE(headerLabel(window, SageLabel::SageLabelVariant::Title)->text(), QStringLiteral("방문고객수"));
    QCOMPARE(controller.metric(), SageSalesMetric::Visitors);
}

void SageMainWindowTest::headerShowsSavedSalesBasisAtStart()
{
    SageTestMallSettingsRepository settings;
    SageSalesBasis savedBasis;
    savedBasis.m_isRefundDeducted = false;
    savedBasis.m_isShippingFeeIncluded = true;
    settings.setSalesBasis(savedBasis);
    SageTestMallSalesSource source;
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);

    SageMainWindow window(controller, m_mallRequestPool, {});

    QCOMPARE(window.findChild<SageHeaderPanel*>()->basisField().text(), QStringLiteral("취소·반품 포함 · 배송비 포함"));
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageMainWindowTest::basisCheckInHeaderRecalculatesDashboard()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setShippingFeePerBin(3000.0);
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageMainWindow window(controller, m_mallRequestPool, {});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTRY_VERIFY(!controller.isBusy());
    SageHeaderPanel* headerPanel = window.findChild<SageHeaderPanel*>();
    const SageSalesKpiStrip* kpiStrip = window.findChild<SageSalesKpiStrip*>();
    const QString totalBefore = kpiStrip->cells().at(0).m_value;
    const int requestCount = source.requests().size();

    QTest::mouseClick(&headerPanel->basisField(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));
    QTest::mouseClick(&headerPanel->basisPopup().shippingFeeCheck(), Qt::LeftButton, Qt::NoModifier, QPoint(8, 16));

    QCOMPARE(controller.salesBasis().m_isShippingFeeIncluded, true);
    QVERIFY(kpiStrip->cells().at(0).m_value != totalBefore);
    QCOMPARE(source.requests().size(), requestCount);
    QTRY_COMPARE(settings.salesBasisSaveCount(), 1);
    QCOMPARE(settings.salesBasis().m_isShippingFeeIncluded, true);
    headerPanel->basisPopup().close();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageMainWindowTest::basisPopupShowsRefundUndeductedNoteWhenDashboardHasSuchMall()
{
    SageTestMallSettingsRepository settings;
    SageTestMallSalesSource source;
    source.setRefundUndeductibleMalls({SageMall::Coupang});
    SageDashboardController controller(source, settings, m_mallSalesStore, m_mallRequestPool);
    SageMainWindow window(controller, m_mallRequestPool, {});
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTRY_VERIFY(!controller.isBusy());
    SageHeaderPanel* headerPanel = window.findChild<SageHeaderPanel*>();

    QTest::mouseClick(&headerPanel->basisField(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));

    QVERIFY(headerPanel->basisPopup().refundUndeductedNoteLabel().isVisible());
    headerPanel->basisPopup().close();

    source.setRefundUndeductibleMalls({});
    controller.refresh(SageSalesPeriodRange::fromRecentDays(30, QDate::currentDate()));
    QTRY_VERIFY(!controller.isBusy());
    QTest::mouseClick(&headerPanel->basisField(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));

    QVERIFY(!headerPanel->basisPopup().refundUndeductedNoteLabel().isVisible());
    headerPanel->basisPopup().close();
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageMainWindowTest::statusBarShowsDashboardStatus()
{
    SageDashboardController controller(m_mallSource, m_mallSettings, m_mallSalesStore, m_mallRequestPool);
    SageMainWindow window(controller, m_mallRequestPool, {});
    window.show();

    const SageElidedLabel* statusLabel = window.statusBar()->findChild<SageElidedLabel*>();
    QCOMPARE(statusLabel->text(), QStringLiteral("처음 데이터를 받는 중 — 0 / 4곳 완료"));
    QVERIFY(!window.statusBar()->isSizeGripEnabled());
    QCOMPARE(window.statusBar()->height(), 24);
    QTRY_VERIFY(!controller.isBusy());
    QCOMPARE(statusLabel->text(), controller.statusText());
    QVERIFY(statusLabel->text().startsWith(QStringLiteral("동기화 완료 4 / 4곳 · ")));
    QVERIFY(statusLabel->toolTip().isEmpty());
    QVERIFY(window.findChild<SageStatusBarPanel*>()->errorDetailButton().isHidden());
    QCOMPARE(statusLabel->mapTo(&window, QPoint()).x() + statusLabel->indent(), 24);
    QCOMPARE(statusLabel->mapTo(&window, QPoint(statusLabel->contentsRect().right() + 1, 0)).x(), window.width() - 24);
}

void SageMainWindowTest::statusBarElidesLongTextWithFullTextToolTip()
{
    SageTestMallSettingsRepository settings;
    settings.m_filePath = QStringLiteral("/settings/%1.ini").arg(QString(120, QLatin1Char('a')));
    settings.setUnlinkedMalls({SageMall::Coupang});
    SageDashboardController controller(m_mallSource, settings, m_mallSalesStore, m_mallRequestPool);
    SageMainWindow window(controller, m_mallRequestPool, {});
    window.resize(1229, 709);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTRY_VERIFY(!controller.isBusy());
    const SageElidedLabel* statusLabel = window.statusBar()->findChild<SageElidedLabel*>();
    const QString fullText = controller.statusText();
    const int textWidth = statusLabel->contentsRect().width() - statusLabel->indent();
    QVERIFY(QFontMetrics(statusLabel->font()).horizontalAdvance(fullText) > textWidth);

    QVERIFY(statusLabel->text().endsWith(QChar(0x2026)));
    QVERIFY(fullText.startsWith(statusLabel->text().chopped(1)));
    QVERIFY(QFontMetrics(statusLabel->font()).horizontalAdvance(statusLabel->text()) <= textWidth);
    QCOMPARE(SageTestToolTip::shownText(statusLabel->toolTip()), fullText);

    window.resize(4000, 709);
    QTRY_COMPARE(statusLabel->text(), fullText);
    QVERIFY(statusLabel->toolTip().isEmpty());
}

void SageMainWindowTest::statusBarShowsHtmlLikeCauseAsTextWithoutServerResponse()
{
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    source.setFailureCause(SageMall::Cafe24, QStringLiteral("<b>연결</b> 실패 (HTTP 502)"));
    source.setFailureServerResponse(SageMall::Cafe24, QStringLiteral("<html><body>502</body></html>"));
    SageDashboardController controller(source, m_mallSettings, m_mallSalesStore, m_mallRequestPool);
    SageMainWindow window(controller, m_mallRequestPool, {});
    window.resize(4000, 709);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTRY_VERIFY(!controller.isBusy());
    const SageElidedLabel* statusLabel = window.statusBar()->findChild<SageElidedLabel*>();

    QVERIFY(controller.statusText().contains(QStringLiteral(" · CAFE24 연동 오류 — <b>연결</b> 실패 (HTTP 502)")));
    QVERIFY(!controller.statusText().contains(QStringLiteral("<html>")));
    QCOMPARE(statusLabel->textFormat(), Qt::PlainText);
    QTRY_COMPARE(statusLabel->text(), controller.statusText());
}

void SageMainWindowTest::statusBarErrorLinkOpensErrorDetailWithFirstErrorMall()
{
    SageTestMallSalesSource source;
    source.setBehavior(SageMall::Coupang, SageTestFetchBehavior::Fail);
    source.setBehavior(SageMall::Cafe24, SageTestFetchBehavior::Fail);
    SageDashboardController controller(source, m_mallSettings, m_mallSalesStore, m_mallRequestPool);
    SageMainWindow window(controller, m_mallRequestPool, {});
    window.resize(1229, 709);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTRY_VERIFY(!controller.isBusy());
    SageStatusBarPanel* statusBarPanel = window.findChild<SageStatusBarPanel*>();
    SageButton& errorLink = statusBarPanel->errorDetailButton();
    QTRY_VERIFY(errorLink.isVisible());
    QCOMPARE(errorLink.mapTo(&window, QPoint(errorLink.width(), 0)).x(), window.width() - 24);
    const SageElidedLabel& statusLabel = statusBarPanel->statusLabel();
    QCOMPARE(errorLink.mapTo(&window, QPoint()).x() - statusLabel.mapTo(&window, QPoint(statusLabel.width(), 0)).x(),
             12);
    std::optional<SageMall> shownMall;
    SageTestModalDriver modalDriver([&shownMall](QDialog& dialog) {
        SageMallErrorDetailDlg* errorDetailDialog = qobject_cast<SageMallErrorDetailDlg*>(&dialog);
        if (errorDetailDialog != nullptr) {
            shownMall = errorDetailDialog->errorList().currentMall();
        }
        dialog.reject();
    });

    QTest::mouseClick(&errorLink, Qt::LeftButton);

    QTRY_COMPARE(modalDriver.titles(), QStringList({QStringLiteral("오류 상세 · 2곳")}));
    QCOMPARE(shownMall, std::optional<SageMall>(SageMall::Coupang));
    QVERIFY(m_mallRequestPool.waitForDone(5000));
}

void SageMainWindowTest::drawsSidebarDividerAndAlignedLines()
{
    SageDashboardController controller(m_mallSource, m_mallSettings, m_mallSalesStore, m_mallRequestPool);
    SageMainWindow window(controller, m_mallRequestPool, {});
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
