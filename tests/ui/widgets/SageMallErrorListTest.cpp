#include "ui/widgets/SageMallErrorList.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"

#include <QApplication>
#include <QColor>
#include <QImage>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QSignalSpy>
#include <QString>
#include <QTest>

#include <optional>

namespace {

SageMallSalesStatusDto errorStatus(SageMall mall, SageMallErrorKind errorKind = SageMallErrorKind::Connection)
{
    SageMallSalesStatusDto status;
    status.m_mall = mall;
    status.m_state = SageMallSalesState::Error;
    status.m_errorKind = errorKind;
    status.m_errorCause = QStringLiteral("인증 만료 (HTTP 401)");
    return status;
}

}

class SageMallErrorListTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void rowsAre48HighAfterTopPadding();
    void firstMallIsCurrentAfterSetting();
    void clickingRowSelectsMallAndSignals();
    void drawsCurrentRowLikeSidebarSelection();
    void unknownMallKeepsCurrentMall();
    void arrowKeysMoveCurrentMallWithinList();
};

void SageMallErrorListTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
    QApplication::setFont(SageFontCatalog::font(SageFontRole::Body));
}

void SageMallErrorListTest::rowsAre48HighAfterTopPadding()
{
    SageMallErrorList list;
    list.setErrorStatuses({errorStatus(SageMall::Naver), errorStatus(SageMall::Coupang)});
    list.resize(176, 300);

    QCOMPARE(list.itemCount(), 2);
    QCOMPARE(list.itemRect(0), QRect(0, 8, 175, 48));
    QCOMPARE(list.itemRect(1), QRect(0, 56, 175, 48));
    QCOMPARE(list.sizeHint().width(), 176);
}

void SageMallErrorListTest::firstMallIsCurrentAfterSetting()
{
    SageMallErrorList list;
    QVERIFY(!list.currentMall().has_value());

    list.setErrorStatuses({errorStatus(SageMall::Coupang), errorStatus(SageMall::Cafe24)});

    QCOMPARE(list.currentMall(), std::optional<SageMall>(SageMall::Coupang));
}

void SageMallErrorListTest::clickingRowSelectsMallAndSignals()
{
    SageMallErrorList list;
    list.setErrorStatuses({errorStatus(SageMall::Naver), errorStatus(SageMall::Cafe24)});
    list.resize(176, 300);
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));
    QSignalSpy changedSpy(&list, &SageMallErrorList::currentMallChanged);

    QTest::mouseClick(&list, Qt::LeftButton, Qt::NoModifier, list.itemRect(1).center());

    QCOMPARE(list.currentMall(), std::optional<SageMall>(SageMall::Cafe24));
    QCOMPARE(changedSpy.count(), 1);
    QCOMPARE(changedSpy.at(0).at(0).value<SageMall>(), SageMall::Cafe24);

    QTest::mouseClick(&list, Qt::LeftButton, Qt::NoModifier, list.itemRect(1).center());
    QCOMPARE(changedSpy.count(), 1);
}

void SageMallErrorListTest::drawsCurrentRowLikeSidebarSelection()
{
    SageMallErrorList list;
    list.setErrorStatuses(
        {errorStatus(SageMall::Naver), errorStatus(SageMall::Coupang, SageMallErrorKind::RocketGrowth)});
    list.resize(176, 300);
    list.show();
    QVERIFY(QTest::qWaitForWindowExposed(&list));

    const QImage image = list.grab().toImage();

    QCOMPARE(image.pixelColor(1, 30), QColor(154, 107, 63));
    QCOMPARE(image.pixelColor(3, 30), QColor(242, 238, 231));
    QCOMPARE(image.pixelColor(170, 12), QColor(242, 238, 231));
    QCOMPARE(image.pixelColor(1, 80), QColor(250, 248, 244));
    QCOMPARE(image.pixelColor(170, 80), QColor(250, 248, 244));
    QCOMPARE(image.pixelColor(170, 4), QColor(250, 248, 244));
    QCOMPARE(image.pixelColor(175, 30), QColor(237, 232, 224));
    QCOMPARE(image.pixelColor(175, 200), QColor(237, 232, 224));
}

void SageMallErrorListTest::unknownMallKeepsCurrentMall()
{
    SageMallErrorList list;
    list.setErrorStatuses({errorStatus(SageMall::Naver), errorStatus(SageMall::Cafe24)});
    QSignalSpy changedSpy(&list, &SageMallErrorList::currentMallChanged);

    list.setCurrentMall(SageMall::Kurly);

    QCOMPARE(list.currentMall(), std::optional<SageMall>(SageMall::Naver));
    QCOMPARE(changedSpy.count(), 0);
}

void SageMallErrorListTest::arrowKeysMoveCurrentMallWithinList()
{
    SageMallErrorList list;
    list.setErrorStatuses(
        {errorStatus(SageMall::Naver), errorStatus(SageMall::Coupang), errorStatus(SageMall::Cafe24)});
    QCOMPARE(list.focusPolicy(), Qt::StrongFocus);
    QSignalSpy changedSpy(&list, &SageMallErrorList::currentMallChanged);

    QTest::keyClick(&list, Qt::Key_Up);
    QCOMPARE(list.currentMall(), std::optional<SageMall>(SageMall::Naver));
    QTest::keyClick(&list, Qt::Key_Down);
    QCOMPARE(list.currentMall(), std::optional<SageMall>(SageMall::Coupang));
    QTest::keyClick(&list, Qt::Key_Down);
    QTest::keyClick(&list, Qt::Key_Down);
    QCOMPARE(list.currentMall(), std::optional<SageMall>(SageMall::Cafe24));
    QTest::keyClick(&list, Qt::Key_Up);

    QCOMPARE(list.currentMall(), std::optional<SageMall>(SageMall::Coupang));
    QCOMPARE(changedSpy.count(), 3);
}

QTEST_MAIN(SageMallErrorListTest)

#include "SageMallErrorListTest.moc"
