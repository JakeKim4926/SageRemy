#include "ui/dialogs/SageMallErrorDetailDlg.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "ui/panels/SageMallErrorDetailPanel.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageBadge.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageMallErrorList.h"
#include "ui/widgets/SageRawTextView.h"
#include "ui/widgets/SageWrappedText.h"

#include <QApplication>
#include <QChar>
#include <QClipboard>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QDialog>
#include <QGuiApplication>
#include <QList>
#include <QObject>
#include <QRect>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>
#include <QToolButton>

#include <optional>

namespace {

const QDateTime SAGE_TEST_SYNC_TIME(QDate(2026, 10, 7), QTime(14, 32));

SageMallSalesStatusDto naverError()
{
    SageMallSalesStatusDto status;
    status.m_mall = SageMall::Naver;
    status.m_state = SageMallSalesState::Error;
    status.m_errorCause = QStringLiteral("키 또는 인증 정보가 올바르지 않습니다.");
    return status;
}

SageMallSalesStatusDto coupangError()
{
    SageMallSalesStatusDto status;
    status.m_mall = SageMall::Coupang;
    status.m_state = SageMallSalesState::Error;
    status.m_errorKind = SageMallErrorKind::RocketGrowth;
    status.m_errorCause = QStringLiteral("인증 만료 (HTTP 401)");
    status.m_errorDetail = QStringLiteral("Key=order_count Expected=42 Received=40");
    status.m_errorRequest = QStringLiteral("로켓그로스 paidDateFrom=20260907 paidDateTo=20261006 · 1쪽");
    status.m_errorTime = QDateTime(QDate(2026, 10, 7), QTime(14, 32));
    status.m_lastSuccess = QDateTime(QDate(2026, 10, 6), QTime(22, 40));
    status.m_errorServerResponse = QStringLiteral("{\"code\": 401,\n \"message\": \"Unauthorized\"}");
    return status;
}

QList<SageMallSalesStatusDto> twoErrorStatuses()
{
    return {naverError(), coupangError()};
}

}

class SageMallErrorDetailDlgTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void hasFixedDesignSizeAndCountsMallsInTitle();
    void opensWithRequestedMallSelected();
    void unknownRequestedMallSelectsFirstErrorMall();
    void pickingListRowShowsThatMall();
    void arrowKeyInListShowsNextMall();
    void showsEveryItemWhenPresent();
    void hidesMissingItems();
    void longDetailShrinksServerResponseBox_data();
    void longDetailShrinksServerResponseBox();
    void serverResponseKeepsLineBreaksOrShowsEmptyMessage();
    void copyPutsEveryErrorMallOnClipboardAndRevertsButtonAfterTwoSeconds();
    void escapeRejects();
    void captionCloseButtonRejects();
    void closeButtonIsDefaultAndAccepts();
    void enterInFocusedListAcceptsWithDefaultCloseButton();

private:
    static void showAndWait(SageMallErrorDetailDlg& dialog);
};

void SageMallErrorDetailDlgTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
    QApplication::setFont(SageFontCatalog::font(SageFontRole::Body));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.2.3"));
}

void SageMallErrorDetailDlgTest::showAndWait(SageMallErrorDetailDlg& dialog)
{
    dialog.show();
    QVERIFY(QTest::qWaitForWindowExposed(&dialog));
}

void SageMallErrorDetailDlgTest::hasFixedDesignSizeAndCountsMallsInTitle()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Naver, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);

    QCOMPARE(dialog.size(), QSize(640, 440));
    QCOMPARE(dialog.minimumSize(), QSize(640, 440));
    QCOMPARE(dialog.maximumSize(), QSize(640, 440));
    QCOMPARE(dialog.windowTitle(), QStringLiteral("오류 상세 · 2곳"));
    QCOMPARE(dialog.errorList().width(), 176);
    QCOMPARE(dialog.errorList().itemCount(), 2);
    QCOMPARE(dialog.errorList().itemRect(0).height(), 48);
}

void SageMallErrorDetailDlgTest::opensWithRequestedMallSelected()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Coupang, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);

    QCOMPARE(dialog.errorList().currentMall(), std::optional<SageMall>(SageMall::Coupang));
    QCOMPARE(dialog.detailPanel().mallNameLabel().text(), QStringLiteral("쿠팡 윙"));
    QCOMPARE(dialog.detailPanel().errorBadge().text(), QStringLiteral("로켓그로스 오류"));
}

void SageMallErrorDetailDlgTest::unknownRequestedMallSelectsFirstErrorMall()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Kurly, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);

    QCOMPARE(dialog.errorList().currentMall(), std::optional<SageMall>(SageMall::Naver));
    QCOMPARE(dialog.detailPanel().mallNameLabel().text(), QStringLiteral("네이버 스마트스토어"));
}

void SageMallErrorDetailDlgTest::pickingListRowShowsThatMall()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Naver, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    QVERIFY(dialog.detailPanel().requestText().isHidden());

    QTest::mouseClick(&dialog.errorList(), Qt::LeftButton, Qt::NoModifier, dialog.errorList().itemRect(1).center());

    QCOMPARE(dialog.errorList().currentMall(), std::optional<SageMall>(SageMall::Coupang));
    QCOMPARE(dialog.detailPanel().mallNameLabel().text(), QStringLiteral("쿠팡 윙"));
    QVERIFY(!dialog.detailPanel().requestText().isHidden());
}

void SageMallErrorDetailDlgTest::arrowKeyInListShowsNextMall()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Naver, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);

    QTest::keyClick(&dialog.errorList(), Qt::Key_Down);

    QCOMPARE(dialog.errorList().currentMall(), std::optional<SageMall>(SageMall::Coupang));
    QCOMPARE(dialog.detailPanel().mallNameLabel().text(), QStringLiteral("쿠팡 윙"));
}

void SageMallErrorDetailDlgTest::showsEveryItemWhenPresent()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Coupang, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    const SageMallErrorDetailPanel& panel = dialog.detailPanel();

    QCOMPARE(panel.occurredLabel().text(), QStringLiteral("발생 10.07 14:32"));
    QVERIFY(panel.occurredLabel().isVisible());
    QCOMPARE(panel.causeText().text(), QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(panel.detailText().text(), QStringLiteral("Key=order_count Expected=42 Received=40"));
    QCOMPARE(panel.requestText().text(), QStringLiteral("로켓그로스 paidDateFrom=20260907 paidDateTo=20261006 · 1쪽"));
    QCOMPARE(panel.lastSuccessLabel().text(), QStringLiteral("10.06 22:40"));
    QVERIFY(panel.causeText().isVisible());
    QVERIFY(panel.detailText().isVisible());
    QVERIFY(panel.requestText().isVisible());
    QVERIFY(panel.lastSuccessLabel().isVisible());
    QVERIFY(panel.detailText().geometry().top() > panel.causeText().geometry().bottom());
    QVERIFY(panel.requestText().geometry().top() > panel.detailText().geometry().bottom());
    QVERIFY(panel.lastSuccessLabel().geometry().top() > panel.requestText().geometry().bottom());
}

void SageMallErrorDetailDlgTest::longDetailShrinksServerResponseBox_data()
{
    QTest::addColumn<int>("pairCount");
    QTest::addColumn<bool>("isDetailWhole");
    QTest::addRow("short detail") << 6 << true;
    QTest::addRow("long detail") << 60 << false;
}

void SageMallErrorDetailDlgTest::longDetailShrinksServerResponseBox()
{
    QFETCH(int, pairCount);
    QFETCH(bool, isDetailWhole);
    SageMallSalesStatusDto status = coupangError();
    QStringList pairs;
    for (int index = 0; index < pairCount; ++index) {
        pairs.append(QStringLiteral("Key%1=Value%1").arg(index, 2, 10, QChar(u'0')));
    }
    status.m_errorDetail = pairs.join(QChar(u' '));
    SageMallErrorDetailDlg dialog({status}, SageMall::Coupang, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    const SageMallErrorDetailPanel& panel = dialog.detailPanel();
    const SageWrappedText& detailText = panel.detailText();
    const QRect serverBox = panel.serverResponseView().geometry();
    const int detailLineCount = static_cast<int>(detailText.lines(detailText.width()).size());
    qInfo() << "detail lines" << detailLineCount << "detail" << detailText.geometry() << "server" << serverBox;

    QVERIFY(panel.requestText().geometry().top() > detailText.geometry().bottom());
    QVERIFY(panel.lastSuccessLabel().geometry().top() > panel.requestText().geometry().bottom());
    QVERIFY(serverBox.top() > panel.lastSuccessLabel().geometry().bottom());
    QCOMPARE(serverBox.bottom() + 1, panel.height() - 16);
    QVERIFY(serverBox.height() >= panel.serverResponseView().minimumSizeHint().height());
    QCOMPARE(detailText.height() == detailLineCount * 18, isDetailWhole);

    QGuiApplication::clipboard()->clear();
    QTest::mouseClick(&dialog.copyButton(), Qt::LeftButton);
    QVERIFY(QGuiApplication::clipboard()->text().contains(QStringLiteral("세부: ") + status.m_errorDetail +
                                                          QStringLiteral("\n요청: ")));
}

void SageMallErrorDetailDlgTest::hidesMissingItems()
{
    SageMallErrorDetailDlg dialog({naverError()}, SageMall::Naver, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    const SageMallErrorDetailPanel& panel = dialog.detailPanel();

    QVERIFY(panel.causeText().isVisible());
    QVERIFY(panel.detailText().isHidden());
    QVERIFY(panel.requestText().isHidden());
    QVERIFY(panel.lastSuccessLabel().isHidden());
    QVERIFY(panel.occurredLabel().isHidden());
    QCOMPARE(dialog.windowTitle(), QStringLiteral("오류 상세 · 1곳"));
    QCOMPARE(dialog.errorList().itemCount(), 1);
}

void SageMallErrorDetailDlgTest::serverResponseKeepsLineBreaksOrShowsEmptyMessage()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Coupang, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    QCOMPARE(dialog.detailPanel().serverResponseView().toPlainText(),
             QStringLiteral("{\"code\": 401,\n \"message\": \"Unauthorized\"}"));
    QVERIFY(!dialog.detailPanel().serverResponseView().isShowingEmptyText());

    QTest::mouseClick(&dialog.errorList(), Qt::LeftButton, Qt::NoModifier, dialog.errorList().itemRect(0).center());

    QCOMPARE(dialog.detailPanel().serverResponseView().toPlainText(),
             QStringLiteral("서버가 응답 내용을 보내지 않았습니다."));
    QVERIFY(dialog.detailPanel().serverResponseView().isShowingEmptyText());
}

void SageMallErrorDetailDlgTest::copyPutsEveryErrorMallOnClipboardAndRevertsButtonAfterTwoSeconds()
{
    const QList<SageMallSalesStatusDto> errorStatuses = twoErrorStatuses();
    SageMallErrorDetailDlg dialog(errorStatuses, SageMall::Coupang, QStringLiteral("09.08 ~ 10.07 (30일)"),
                                  SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    QGuiApplication::clipboard()->clear();
    QCOMPARE(dialog.copyButton().text(), QStringLiteral("오류 내용 복사"));

    QTest::mouseClick(&dialog.copyButton(), Qt::LeftButton);

    const QString copiedText = QGuiApplication::clipboard()->text();
    QCOMPARE(copiedText, SageSalesFormatter::errorReportText(errorStatuses, QStringLiteral("09.08 ~ 10.07 (30일)"),
                                                             SAGE_TEST_SYNC_TIME, QStringLiteral("1.2.3")));
    QVERIFY(copiedText.startsWith(QStringLiteral("SageRemy 오류 상세 · 2026.10.07 14:32 · 버전 1.2.3\n")));
    QVERIFY(copiedText.contains(QStringLiteral("[네이버 스마트스토어] 연동 오류")));
    QVERIFY(copiedText.contains(QStringLiteral("[쿠팡 윙] 로켓그로스 오류")));
    QCOMPARE(dialog.copyButton().text(), QStringLiteral("복사했습니다"));
    QTest::qWait(1500);
    QCOMPARE(dialog.copyButton().text(), QStringLiteral("복사했습니다"));
    QTRY_COMPARE_WITH_TIMEOUT(dialog.copyButton().text(), QStringLiteral("오류 내용 복사"), 2000);
}

void SageMallErrorDetailDlgTest::escapeRejects()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Naver, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);

    QTest::keyClick(&dialog, Qt::Key_Escape);

    QCOMPARE(dialog.result(), static_cast<int>(QDialog::Rejected));
    QVERIFY(!dialog.isVisible());
}

void SageMallErrorDetailDlgTest::captionCloseButtonRejects()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Naver, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    QToolButton* captionCloseButton = dialog.findChild<QToolButton*>();
    QVERIFY(captionCloseButton != nullptr);

    QTest::mouseClick(captionCloseButton, Qt::LeftButton);

    QCOMPARE(dialog.result(), static_cast<int>(QDialog::Rejected));
    QVERIFY(!dialog.isVisible());
}

void SageMallErrorDetailDlgTest::closeButtonIsDefaultAndAccepts()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Naver, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    QVERIFY(dialog.closeButton().isDefault());
    QCOMPARE(dialog.closeButton().variant(), SageButton::SageButtonVariant::Primary);
    QCOMPARE(dialog.copyButton().variant(), SageButton::SageButtonVariant::Secondary);
    QVERIFY(dialog.closeButton().width() >= 96);
    QVERIFY(dialog.copyButton().width() >= 96);

    QTest::mouseClick(&dialog.closeButton(), Qt::LeftButton);

    QCOMPARE(dialog.result(), static_cast<int>(QDialog::Accepted));
    QVERIFY(!dialog.isVisible());
}

void SageMallErrorDetailDlgTest::enterInFocusedListAcceptsWithDefaultCloseButton()
{
    SageMallErrorDetailDlg dialog(twoErrorStatuses(), SageMall::Naver, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    dialog.activateWindow();
    dialog.errorList().setFocus();
    QTRY_VERIFY(dialog.errorList().hasFocus());

    QTest::keyClick(&dialog.errorList(), Qt::Key_Return);

    QCOMPARE(dialog.result(), static_cast<int>(QDialog::Accepted));
    QVERIFY(!dialog.isVisible());
}

QTEST_MAIN(SageMallErrorDetailDlgTest)

#include "SageMallErrorDetailDlgTest.moc"
