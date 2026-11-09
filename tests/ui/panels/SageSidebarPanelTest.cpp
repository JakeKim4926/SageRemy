#include "ui/panels/SageSidebarPanel.h"

#include "SageDefine.h"
#include "core/auth/SageAuthSession.h"
#include "core/auth/SageUserDto.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageLabel.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QColor>
#include <QDialog>
#include <QImage>
#include <QModelIndex>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QSignalSpy>
#include <QString>
#include <QTest>
#include <QTimer>
#include <QTreeView>

class SageSidebarPanelTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void treeListsMetricsAndEtc();
    void startsWithRevenueSelected();
    void selectingOtherMetricEmitsOnce();
    void changePasswordWhileLoggedOutWarnsAndRestores();
    void changePasswordWhileLoggedInRequestsAndRestores();
    void mallConnectionWhileLoggedOutRequestsAndRestores_data();
    void mallConnectionWhileLoggedOutRequestsAndRestores();
    void clickingGroupKeepsMetricSelected();
    void drawsSidebarSurfaceDividerAndSelection();

private:
    QTreeView* tree(SageSidebarPanel& panel) const;
    QModelIndex itemIndex(SageSidebarPanel& panel, int groupRow, int row) const;
    void closeNextModal();

private:
    SageAuthSession m_authSession;
    QString m_modalTitle;
    int m_modalCount = 0;
};

void SageSidebarPanelTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
}

void SageSidebarPanelTest::init()
{
    m_authSession.logout();
    m_modalTitle.clear();
    m_modalCount = 0;
}

QTreeView* SageSidebarPanelTest::tree(SageSidebarPanel& panel) const
{
    return panel.findChild<QTreeView*>();
}

QModelIndex SageSidebarPanelTest::itemIndex(SageSidebarPanel& panel, int groupRow, int row) const
{
    const QAbstractItemModel* model = tree(panel)->model();
    return model->index(row, 0, model->index(groupRow, 0));
}

void SageSidebarPanelTest::closeNextModal()
{
    QTimer::singleShot(0, this, [this]() {
        QDialog* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        if (dialog != nullptr) {
            m_modalTitle = dialog->windowTitle();
            ++m_modalCount;
            dialog->reject();
        }
    });
}

void SageSidebarPanelTest::treeListsMetricsAndEtc()
{
    SageSidebarPanel panel(m_authSession);
    const QAbstractItemModel* model = tree(panel)->model();

    QCOMPARE(model->rowCount(), 2);
    QCOMPARE(model->index(0, 0).data().toString(), QStringLiteral("매출 분석"));
    QCOMPARE(model->rowCount(model->index(0, 0)), 4);
    QCOMPARE(itemIndex(panel, 0, 0).data().toString(), QStringLiteral("총매출"));
    QCOMPARE(itemIndex(panel, 0, 1).data().toString(), QStringLiteral("방문고객수"));
    QCOMPARE(itemIndex(panel, 0, 2).data().toString(), QStringLiteral("상품결제단가"));
    QCOMPARE(itemIndex(panel, 0, 3).data().toString(), QStringLiteral("구매전환율"));
    QCOMPARE(model->index(1, 0).data().toString(), QStringLiteral("기타"));
    QCOMPARE(model->rowCount(model->index(1, 0)), 4);
    QCOMPARE(itemIndex(panel, 1, 0).data().toString(), QStringLiteral("비밀번호 변경"));
    QCOMPARE(itemIndex(panel, 1, 1).data().toString(), QStringLiteral("네이버 연결 확인"));
    QCOMPARE(itemIndex(panel, 1, 2).data().toString(), QStringLiteral("쿠팡 연결 확인"));
    QCOMPARE(itemIndex(panel, 1, 3).data().toString(), QStringLiteral("CAFE24 연결 확인"));
}

void SageSidebarPanelTest::startsWithRevenueSelected()
{
    SageSidebarPanel panel(m_authSession);

    QCOMPARE(panel.selectedMetric(), SageSalesMetric::Revenue);
    QCOMPARE(tree(panel)->currentIndex(), itemIndex(panel, 0, 0));
}

void SageSidebarPanelTest::selectingOtherMetricEmitsOnce()
{
    SageSidebarPanel panel(m_authSession);
    QSignalSpy metricSpy(&panel, &SageSidebarPanel::metricSelected);

    tree(panel)->setCurrentIndex(itemIndex(panel, 0, 3));
    tree(panel)->setCurrentIndex(itemIndex(panel, 0, 3));

    QCOMPARE(metricSpy.count(), 1);
    QCOMPARE(metricSpy.at(0).at(0).value<SageSalesMetric>(), SageSalesMetric::ConversionRate);
    QCOMPARE(panel.selectedMetric(), SageSalesMetric::ConversionRate);
}

void SageSidebarPanelTest::changePasswordWhileLoggedOutWarnsAndRestores()
{
    SageSidebarPanel panel(m_authSession);
    QSignalSpy passwordSpy(&panel, &SageSidebarPanel::passwordChangeRequested);
    closeNextModal();

    tree(panel)->setCurrentIndex(itemIndex(panel, 1, 0));

    QCOMPARE(m_modalCount, 1);
    QCOMPARE(passwordSpy.count(), 0);
    QCOMPARE(tree(panel)->currentIndex(), itemIndex(panel, 0, 0));
}

void SageSidebarPanelTest::changePasswordWhileLoggedInRequestsAndRestores()
{
    m_authSession.setLogin(SageUserDto());
    SageSidebarPanel panel(m_authSession);
    QSignalSpy passwordSpy(&panel, &SageSidebarPanel::passwordChangeRequested);
    QSignalSpy metricSpy(&panel, &SageSidebarPanel::metricSelected);
    closeNextModal();

    tree(panel)->setCurrentIndex(itemIndex(panel, 1, 0));
    QCoreApplication::processEvents();

    QCOMPARE(m_modalCount, 0);
    QCOMPARE(passwordSpy.count(), 1);
    QCOMPARE(metricSpy.count(), 0);
    QCOMPARE(tree(panel)->currentIndex(), itemIndex(panel, 0, 0));
}

void SageSidebarPanelTest::mallConnectionWhileLoggedOutRequestsAndRestores_data()
{
    QTest::addColumn<int>("row");
    QTest::addColumn<SageMall>("mall");

    QTest::newRow("naver") << 1 << SageMall::Naver;
    QTest::newRow("coupang") << 2 << SageMall::Coupang;
    QTest::newRow("cafe24") << 3 << SageMall::Cafe24;
}

void SageSidebarPanelTest::mallConnectionWhileLoggedOutRequestsAndRestores()
{
    QFETCH(int, row);
    QFETCH(SageMall, mall);
    SageSidebarPanel panel(m_authSession);
    tree(panel)->setCurrentIndex(itemIndex(panel, 0, 3));
    QSignalSpy mallSpy(&panel, &SageSidebarPanel::mallConnectionRequested);
    QSignalSpy metricSpy(&panel, &SageSidebarPanel::metricSelected);
    closeNextModal();

    tree(panel)->setCurrentIndex(itemIndex(panel, 1, row));
    QCoreApplication::processEvents();

    QVERIFY(!m_authSession.isLoggedIn());
    QCOMPARE(m_modalCount, 0);
    QCOMPARE(mallSpy.count(), 1);
    QCOMPARE(mallSpy.at(0).at(0).value<SageMall>(), mall);
    QCOMPARE(metricSpy.count(), 0);
    QCOMPARE(tree(panel)->currentIndex(), itemIndex(panel, 0, 3));
    QCOMPARE(panel.selectedMetric(), SageSalesMetric::ConversionRate);
}

void SageSidebarPanelTest::clickingGroupKeepsMetricSelected()
{
    SageSidebarPanel panel(m_authSession);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    QTreeView* view = tree(panel);

    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                      view->visualRect(view->model()->index(0, 0)).center());

    QVERIFY(view->selectionModel()->isSelected(itemIndex(panel, 0, 0)));
    QCOMPARE(panel.selectedMetric(), SageSalesMetric::Revenue);
}

void SageSidebarPanelTest::drawsSidebarSurfaceDividerAndSelection()
{
    SageSidebarPanel panel(m_authSession);
    panel.resize(panel.width(), 600);
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
    const QTreeView* view = tree(panel);
    const QRect selectedRow = view->visualRect(itemIndex(panel, 0, 0)).translated(view->mapTo(&panel, QPoint()));

    const QImage image = panel.grab().toImage();

    QCOMPARE(panel.width(), 220);
    QCOMPARE(image.pixelColor(200, 10), QColor(36, 31, 26));
    QCOMPARE(image.pixelColor(200, 56), QColor(51, 44, 37));
    QCOMPARE(view->mapTo(&panel, QPoint()).y(), 72);
    QCOMPARE(selectedRow.height(), 34);
    QCOMPARE(image.pixelColor(1, selectedRow.center().y()), QColor(154, 107, 63));
    QCOMPARE(image.pixelColor(200, selectedRow.center().y()), QColor(58, 49, 41));
    QCOMPARE(panel.findChild<SageLabel*>()->font().family(), QStringLiteral("Gmarket Sans TTF"));
}

QTEST_MAIN(SageSidebarPanelTest)

#include "SageSidebarPanelTest.moc"
