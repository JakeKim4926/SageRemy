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
#include <QPoint>
#include <QRect>
#include <QScrollArea>
#include <QScrollBar>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>
#include <QToolButton>
#include <QWidget>
#include <QtTypes>

#include <optional>

namespace {

const QDateTime SAGE_TEST_SYNC_TIME(QDate(2026, 10, 7), QTime(14, 32), kstTimeZone());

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
    status.m_errorTime = QDateTime(QDate(2026, 10, 7), QTime(14, 32), kstTimeZone());
    status.m_lastSuccess = QDateTime(QDate(2026, 10, 6), QTime(22, 40), kstTimeZone());
    status.m_errorServerResponse = QStringLiteral("{\"code\": 401,\n \"message\": \"Unauthorized\"}");
    status.m_errorServerResponseState = SageMallServerResponseState::Raw;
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
    void shortContentServerBoxFillsRemainingHeight();
    void longDetailScrollsWholeContentWithoutCuttingDetailOrServerResponse();
    void titleRowStaysWhenContentScrolls();
    void switchingBetweenLongAndShortMallRelaysOutScrollAndServerBox();
    void choosingAnotherMallScrollsDetailBackToTop();
    void serverResponseKeepsLineBreaksOrShowsEmptyMessage();
    void serverResponseBoxShowsNoteForEachState_data();
    void serverResponseBoxShowsNoteForEachState();
    void copyPutsEveryErrorMallOnClipboardAndRevertsButtonAfterTwoSeconds();
    void escapeRejects();
    void captionCloseButtonRejects();
    void closeButtonIsDefaultAndAccepts();
    void enterInFocusedListAcceptsWithDefaultCloseButton();

private:
    static void showAndWait(SageMallErrorDetailDlg& dialog);
    static SageMallSalesStatusDto longDetailError();
    static QRect geometryInViewport(const SageMallErrorDetailPanel& panel, const QWidget& widget);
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

SageMallSalesStatusDto SageMallErrorDetailDlgTest::longDetailError()
{
    SageMallSalesStatusDto status = coupangError();
    QStringList detailLines;
    for (int index = 0; index < 20; ++index) {
        detailLines.append(QStringLiteral("Key%1=Value%1").arg(index, 2, 10, QChar(u'0')));
    }
    status.m_errorDetail = detailLines.join(QChar(u'\n'));
    status.m_errorServerResponse = QString(300, QChar(u'a'));
    return status;
}

QRect SageMallErrorDetailDlgTest::geometryInViewport(const SageMallErrorDetailPanel& panel, const QWidget& widget)
{
    const QWidget* viewport = panel.detailScrollArea().viewport();
    return QRect(widget.mapTo(viewport, QPoint(0, 0)), widget.size());
}

void SageMallErrorDetailDlgTest::shortContentServerBoxFillsRemainingHeight()
{
    SageMallErrorDetailDlg dialog({coupangError()}, SageMall::Coupang, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    const SageMallErrorDetailPanel& panel = dialog.detailPanel();
    const QScrollArea& scrollArea = panel.detailScrollArea();
    const SageRawTextView& serverBox = panel.serverResponseView();
    const QRect serverRect = geometryInViewport(panel, serverBox);

    QCOMPARE(scrollArea.verticalScrollBar()->maximum(), 0);
    QCOMPARE(serverRect.bottom() + 1, scrollArea.viewport()->height() - 16);
    QVERIFY(serverRect.height() > serverBox.heightForWidth(serverBox.width()));
    QVERIFY(serverRect.height() >= 72);
    QCOMPARE(serverBox.verticalScrollBarPolicy(), Qt::ScrollBarAlwaysOff);
    QCOMPARE(serverBox.verticalScrollBar()->maximum(), 0);
}

void SageMallErrorDetailDlgTest::longDetailScrollsWholeContentWithoutCuttingDetailOrServerResponse()
{
    SageMallErrorDetailDlg dialog({longDetailError()}, SageMall::Coupang, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    const SageMallErrorDetailPanel& panel = dialog.detailPanel();
    const QScrollArea& scrollArea = panel.detailScrollArea();
    const SageWrappedText& detailText = panel.detailText();
    const SageRawTextView& serverBox = panel.serverResponseView();
    const QRect serverRect = geometryInViewport(panel, serverBox);
    const QWidget& content = *scrollArea.widget();
    qInfo() << "detail" << detailText.geometry() << "server" << serverRect << "content" << content.size() << "viewport"
            << scrollArea.viewport()->size();

    QCOMPARE(detailText.lines(detailText.width()).size(), 20);
    QCOMPARE(detailText.height(), 20 * 18);
    QVERIFY(panel.requestText().geometry().top() > detailText.geometry().bottom());
    QVERIFY(panel.lastSuccessLabel().geometry().top() > panel.requestText().geometry().bottom());
    QVERIFY(serverRect.top() > geometryInViewport(panel, panel.lastSuccessLabel()).bottom());
    QVERIFY(serverBox.heightForWidth(serverBox.width()) > 72);
    QCOMPARE(serverRect.height(), serverBox.heightForWidth(serverBox.width()));
    QCOMPARE(serverBox.verticalScrollBar()->maximum(), 0);
    QVERIFY(content.height() > scrollArea.viewport()->height());
    QVERIFY(scrollArea.verticalScrollBar()->isVisible());
    QCOMPARE(scrollArea.verticalScrollBar()->maximum(), content.height() - scrollArea.viewport()->height());
    QCOMPARE(serverBox.mapTo(&content, QPoint(0, 0)).y() + serverBox.height(), content.height() - 16);
    QCOMPARE(serverRect.left(), 20);
    QCOMPARE(serverRect.right() + 1, scrollArea.viewport()->width() - 20);
    QCOMPARE(scrollArea.geometry().left(), 0);
    QCOMPARE(scrollArea.geometry().right() + 1, panel.width());

    QGuiApplication::clipboard()->clear();
    QTest::mouseClick(&dialog.copyButton(), Qt::LeftButton);
    QVERIFY(QGuiApplication::clipboard()->text().contains(QStringLiteral("세부: ") + longDetailError().m_errorDetail +
                                                          QStringLiteral("\n요청: ")));
}

void SageMallErrorDetailDlgTest::titleRowStaysWhenContentScrolls()
{
    SageMallErrorDetailDlg dialog({longDetailError()}, SageMall::Coupang, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    const SageMallErrorDetailPanel& panel = dialog.detailPanel();
    const QScrollArea& scrollArea = panel.detailScrollArea();
    QVERIFY(!scrollArea.isAncestorOf(&panel.mallNameLabel()));
    QVERIFY(scrollArea.isAncestorOf(&panel.causeText()));
    QCOMPARE(panel.mallNameLabel().mapTo(&panel, QPoint(0, 0)), QPoint(20, 16));
    QCOMPARE(scrollArea.geometry().top(), 16 + 24 + 12);
    const QPoint titleBefore = panel.mallNameLabel().mapTo(&dialog, QPoint(0, 0));
    const QPoint causeBefore = panel.causeText().mapTo(&dialog, QPoint(0, 0));

    QScrollBar* scrollBar = scrollArea.verticalScrollBar();
    scrollBar->setValue(scrollBar->maximum());
    QCoreApplication::processEvents();

    QVERIFY(scrollBar->maximum() > 0);
    QCOMPARE(panel.mallNameLabel().mapTo(&dialog, QPoint(0, 0)), titleBefore);
    QCOMPARE(panel.causeText().mapTo(&dialog, QPoint(0, 0)), causeBefore - QPoint(0, scrollBar->maximum()));
}

void SageMallErrorDetailDlgTest::switchingBetweenLongAndShortMallRelaysOutScrollAndServerBox()
{
    SageMallErrorDetailDlg dialog({naverError(), longDetailError()}, SageMall::Coupang, QStringLiteral("기간"),
                                  SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    const SageMallErrorDetailPanel& panel = dialog.detailPanel();
    const QScrollArea& scrollArea = panel.detailScrollArea();
    const SageRawTextView& serverBox = panel.serverResponseView();
    QVERIFY(scrollArea.verticalScrollBar()->maximum() > 0);
    QCOMPARE(serverBox.height(), serverBox.heightForWidth(serverBox.width()));

    QTest::mouseClick(&dialog.errorList(), Qt::LeftButton, Qt::NoModifier, dialog.errorList().itemRect(0).center());

    QCOMPARE(dialog.errorList().currentMall(), std::optional<SageMall>(SageMall::Naver));
    QTRY_COMPARE(scrollArea.verticalScrollBar()->maximum(), 0);
    QTRY_COMPARE(geometryInViewport(panel, serverBox).bottom() + 1, scrollArea.viewport()->height() - 16);
    QVERIFY(serverBox.height() > serverBox.heightForWidth(serverBox.width()));
    QVERIFY(serverBox.height() >= 72);

    QTest::mouseClick(&dialog.errorList(), Qt::LeftButton, Qt::NoModifier, dialog.errorList().itemRect(1).center());

    QCOMPARE(dialog.errorList().currentMall(), std::optional<SageMall>(SageMall::Coupang));
    QTRY_VERIFY(scrollArea.verticalScrollBar()->maximum() > 0);
    QTRY_COMPARE(serverBox.height(), serverBox.heightForWidth(serverBox.width()));
    QCOMPARE(panel.detailText().height(), 20 * 18);
    QCOMPARE(serverBox.verticalScrollBar()->maximum(), 0);
}

void SageMallErrorDetailDlgTest::choosingAnotherMallScrollsDetailBackToTop()
{
    SageMallSalesStatusDto longNaver = longDetailError();
    longNaver.m_mall = SageMall::Naver;
    SageMallErrorDetailDlg dialog({longNaver, longDetailError()}, SageMall::Coupang, QStringLiteral("기간"),
                                  SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);
    QScrollBar* scrollBar = dialog.detailPanel().detailScrollArea().verticalScrollBar();
    QCOMPARE(scrollBar->value(), 0);
    scrollBar->setValue(scrollBar->maximum());
    QVERIFY(scrollBar->value() > 0);

    QTest::mouseClick(&dialog.errorList(), Qt::LeftButton, Qt::NoModifier, dialog.errorList().itemRect(0).center());

    QCOMPARE(dialog.errorList().currentMall(), std::optional<SageMall>(SageMall::Naver));
    QTRY_VERIFY(scrollBar->maximum() > 0);
    QCOMPARE(scrollBar->value(), 0);
    scrollBar->setValue(scrollBar->maximum());

    QTest::keyClick(&dialog.errorList(), Qt::Key_Down);

    QCOMPARE(dialog.errorList().currentMall(), std::optional<SageMall>(SageMall::Coupang));
    QTRY_VERIFY(scrollBar->maximum() > 0);
    QCOMPARE(scrollBar->value(), 0);

    SageMallErrorDetailDlg reopenedDialog({longNaver, longDetailError()}, SageMall::Coupang, QStringLiteral("기간"),
                                          SAGE_TEST_SYNC_TIME);
    showAndWait(reopenedDialog);
    QVERIFY(reopenedDialog.detailPanel().detailScrollArea().verticalScrollBar()->maximum() > 0);
    QCOMPARE(reopenedDialog.detailPanel().detailScrollArea().verticalScrollBar()->value(), 0);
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
    QVERIFY(!dialog.detailPanel().serverResponseView().isShowingNoteText());

    QTest::mouseClick(&dialog.errorList(), Qt::LeftButton, Qt::NoModifier, dialog.errorList().itemRect(0).center());

    QCOMPARE(dialog.detailPanel().serverResponseView().toPlainText(),
             QStringLiteral("서버가 응답 내용을 보내지 않았습니다."));
    QVERIFY(dialog.detailPanel().serverResponseView().isShowingNoteText());
}

void SageMallErrorDetailDlgTest::serverResponseBoxShowsNoteForEachState_data()
{
    QTest::addColumn<SageMallServerResponseState>("state");
    QTest::addColumn<std::optional<qint64>>("bytes");
    QTest::addColumn<QString>("detail");
    QTest::addColumn<QString>("expectedText");
    QTest::addRow("missing") << SageMallServerResponseState::Missing << std::optional<qint64>() << QString()
                             << QStringLiteral("서버가 응답 내용을 보내지 않았습니다.");
    QTest::addRow("too long with detail")
        << SageMallServerResponseState::TooLong << std::optional<qint64>(421888)
        << QStringLiteral("Key=paidAt Value=null")
        << QStringLiteral("응답은 정상으로 받았지만 300자가 넘어(412 KB) 담지 않았습니다.\n"
                          "문제가 된 값은 위 「세부」 줄에 있습니다.");
    QTest::addRow("too long without detail")
        << SageMallServerResponseState::TooLong << std::optional<qint64>(421888) << QString()
        << QStringLiteral("응답은 정상으로 받았지만 300자가 넘어(412 KB) 담지 않았습니다.");
    QTest::addRow("combined with detail")
        << SageMallServerResponseState::Combined << std::optional<qint64>()
        << QStringLiteral("Key=orders/count Expected=2 Received=1")
        << QStringLiteral("여러 응답을 합쳐 비교한 결과라 응답 원문은 담지 않았습니다.\n"
                          "문제가 된 값은 위 「세부」 줄에 있습니다.");
    QTest::addRow("app error with detail")
        << SageMallServerResponseState::NotApplicable << std::optional<qint64>()
        << QStringLiteral("File=D:/data/sageremy.ini")
        << QStringLiteral(
               "서버와 관계없이 SageRemy 안에서 난 오류입니다.\n원인이 된 파일 · 값은 위 「세부」 줄에 있습니다.");
    QTest::addRow("app error without detail")
        << SageMallServerResponseState::NotApplicable << std::optional<qint64>() << QString()
        << QStringLiteral("서버와 관계없이 SageRemy 안에서 난 오류입니다.");
}

void SageMallErrorDetailDlgTest::serverResponseBoxShowsNoteForEachState()
{
    QFETCH(SageMallServerResponseState, state);
    QFETCH(std::optional<qint64>, bytes);
    QFETCH(QString, detail);
    QFETCH(QString, expectedText);
    SageMallSalesStatusDto status = naverError();
    status.m_errorServerResponseState = state;
    status.m_errorServerResponseBytes = bytes;
    status.m_errorDetail = detail;
    SageMallErrorDetailDlg dialog({status}, SageMall::Naver, QStringLiteral("기간"), SAGE_TEST_SYNC_TIME);
    showAndWait(dialog);

    QCOMPARE(dialog.detailPanel().serverResponseView().toPlainText(), expectedText);
    QVERIFY(dialog.detailPanel().serverResponseView().isShowingNoteText());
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
