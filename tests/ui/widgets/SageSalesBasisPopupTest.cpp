#include "ui/widgets/SageSalesBasisPopup.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBasis.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageCheckBox.h"
#include "ui/widgets/SageLabel.h"

#include <QApplication>
#include <QColor>
#include <QFontMetrics>
#include <QImage>
#include <QList>
#include <QObject>
#include <QPalette>
#include <QPoint>
#include <QRect>
#include <QSignalSpy>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QWidget>

namespace {

SageSalesBasis makeBasis(bool isRefundDeducted, bool isShippingFeeIncluded)
{
    SageSalesBasis basis;
    basis.m_isRefundDeducted = isRefundDeducted;
    basis.m_isShippingFeeIncluded = isShippingFeeIncluded;
    return basis;
}

QColor darkestColor(const QImage& image, const QRect& area)
{
    QColor darkest(Qt::white);
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            if (image.pixelColor(x, y).lightness() < darkest.lightness()) {
                darkest = image.pixelColor(x, y);
            }
        }
    }
    return darkest;
}

}

class SageSalesBasisPopupTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void layoutFollowsDesign();
    void refundUndeductedNoteSitsBelowRefundNoteInTwoLines();
    void refundUndeductedNoteStaysWhenRefundIsTurnedOff();
    void checksFollowMetric_data();
    void checksFollowMetric();
    void clickingCheckEmitsChangedBasisAndKeepsOtherValue();
    void escapeClosesPopup();
    void outsideClickClosesPopup();
    void drawsSixteenPixelBoxesAndPlaceholderBlockedText();
};

void SageSalesBasisPopupTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

void SageSalesBasisPopupTest::layoutFollowsDesign()
{
    QWidget host;
    SageSalesBasisPopup popup(&host);
    popup.openBasis(SageSalesMetric::Revenue, SageSalesBasis{}, false);
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    QCOMPARE(popup.width(), 300);
    QCOMPARE(popup.height(), 126);
    QCOMPARE(popup.refundCheck().geometry(), QRect(17, 9, 266, 32));
    QCOMPARE(popup.shippingFeeCheck().geometry(), QRect(17, 65, 266, 32));
    QCOMPARE(popup.shippingFeeNoteLabel().geometry(), QRect(17, 97, 266, 16));
    QCOMPARE(popup.shippingFeeNoteLabel().contentsRect().left(), 24);
    QCOMPARE(popup.refundCheck().text(), QStringLiteral("취소 · 반품 차감"));
    QCOMPARE(popup.shippingFeeCheck().text(), QStringLiteral("배송비 포함"));
    const QList<SageLabel*> notes = popup.findChildren<SageLabel*>();
    QCOMPARE(notes.size(), 3);
    QCOMPARE(notes.at(0)->text(), QStringLiteral("끄면 취소 · 반품된 주문도 매출에 넣습니다"));
    QCOMPARE(notes.at(0)->geometry(), QRect(17, 41, 266, 16));
    QVERIFY(!popup.refundUndeductedNoteLabel().isVisible());
    QCOMPARE(notes.at(2)->text(), QStringLiteral("결제 금액에 배송비를 더합니다"));
    popup.close();
}

void SageSalesBasisPopupTest::refundUndeductedNoteSitsBelowRefundNoteInTwoLines()
{
    QWidget host;
    SageSalesBasisPopup popup(&host);
    popup.openBasis(SageSalesMetric::Revenue, SageSalesBasis{}, true);
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));
    const SageLabel& note = popup.refundUndeductedNoteLabel();

    QVERIFY(note.isVisible());
    QCOMPARE(note.text(), QStringLiteral("쿠팡 로켓그로스 주문은 취소 · 반품을 알 수 없어\n결제 금액 그대로 넣습니다"));
    QCOMPARE(note.variant(), SageLabel::SageLabelVariant::SecondaryCaption);
    QCOMPARE(note.geometry(), QRect(17, 57, 266, 36));
    QCOMPARE(note.contentsRect(), QRect(24, 4, 242, 32));
    QVERIFY(note.wordWrap());
    QCOMPARE(note.alignment(), Qt::AlignLeft | Qt::AlignTop);
    const QFontMetrics metrics(note.font());
    const QStringList noteLines = note.text().split(QChar::LineFeed);
    QCOMPARE(noteLines.size(), 2);
    for (const QString& noteLine : noteLines) {
        QVERIFY(metrics.horizontalAdvance(noteLine) <= note.contentsRect().width());
    }
    const QRect noteTextRect =
        metrics.boundingRect(QRect(0, 0, note.contentsRect().width(), 1000), Qt::TextWordWrap, note.text());
    QVERIFY2(
        noteTextRect.height() <= note.contentsRect().height(),
        qPrintable(QStringLiteral("text height %1, contents height %2, line spacing %3, font height %4, leading %5")
                       .arg(noteTextRect.height())
                       .arg(note.contentsRect().height())
                       .arg(metrics.lineSpacing())
                       .arg(metrics.height())
                       .arg(metrics.leading())));
    QCOMPARE(popup.shippingFeeCheck().geometry(), QRect(17, 101, 266, 32));
    QCOMPARE(popup.height(), 162);
    popup.close();

    popup.openBasis(SageSalesMetric::Revenue, SageSalesBasis{}, false);
    QVERIFY(!note.isVisibleTo(&popup));
    QCOMPARE(popup.height(), 126);
}

void SageSalesBasisPopupTest::refundUndeductedNoteStaysWhenRefundIsTurnedOff()
{
    QWidget host;
    SageSalesBasisPopup popup(&host);
    popup.openBasis(SageSalesMetric::Revenue, makeBasis(true, false), true);
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    QTest::mouseClick(&popup.refundCheck(), Qt::LeftButton, Qt::NoModifier, QPoint(8, 16));

    QVERIFY(!popup.refundCheck().isChecked());
    QVERIFY(popup.refundUndeductedNoteLabel().isVisible());
    QCOMPARE(popup.height(), 162);
    popup.close();
}

void SageSalesBasisPopupTest::checksFollowMetric_data()
{
    QTest::addColumn<int>("metric");
    QTest::addColumn<bool>("isShippingFeeEnabled");
    QTest::addColumn<bool>("isShippingFeeChecked");
    QTest::addColumn<QString>("shippingFeeNote");

    QTest::newRow("revenue") << static_cast<int>(SageSalesMetric::Revenue) << true << true
                             << QStringLiteral("결제 금액에 배송비를 더합니다");
    QTest::newRow("averageOrderValue") << static_cast<int>(SageSalesMetric::AverageOrderValue) << false << false
                                       << QStringLiteral("상품결제단가는 늘 배송비를 빼고 계산합니다");
    QTest::newRow("conversionRate") << static_cast<int>(SageSalesMetric::ConversionRate) << false << false
                                    << QStringLiteral("구매전환율에는 적용되지 않습니다");
}

void SageSalesBasisPopupTest::checksFollowMetric()
{
    QFETCH(int, metric);
    QFETCH(bool, isShippingFeeEnabled);
    QFETCH(bool, isShippingFeeChecked);
    QFETCH(QString, shippingFeeNote);
    QWidget host;
    SageSalesBasisPopup popup(&host);

    popup.openBasis(static_cast<SageSalesMetric>(metric), makeBasis(true, true), false);

    QVERIFY(popup.refundCheck().isEnabled());
    QVERIFY(popup.refundCheck().isChecked());
    QCOMPARE(popup.shippingFeeCheck().isEnabled(), isShippingFeeEnabled);
    QCOMPARE(popup.shippingFeeCheck().isChecked(), isShippingFeeChecked);
    QCOMPARE(popup.shippingFeeNoteLabel().text(), shippingFeeNote);

    popup.openBasis(static_cast<SageSalesMetric>(metric), makeBasis(false, false), false);
    QVERIFY(!popup.refundCheck().isChecked());
    QVERIFY(!popup.shippingFeeCheck().isChecked());
}

void SageSalesBasisPopupTest::clickingCheckEmitsChangedBasisAndKeepsOtherValue()
{
    QWidget host;
    SageSalesBasisPopup popup(&host);
    QSignalSpy changedSpy(&popup, &SageSalesBasisPopup::basisChanged);
    popup.openBasis(SageSalesMetric::AverageOrderValue, makeBasis(true, true), false);
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    QTest::mouseClick(&popup.refundCheck(), Qt::LeftButton, Qt::NoModifier, QPoint(8, 16));

    QCOMPARE(changedSpy.count(), 1);
    const SageSalesBasis afterRefund = changedSpy.at(0).at(0).value<SageSalesBasis>();
    QCOMPARE(afterRefund.m_isRefundDeducted, false);
    QCOMPARE(afterRefund.m_isShippingFeeIncluded, true);
    QVERIFY(popup.isVisible());

    QTest::mouseClick(&popup.shippingFeeCheck(), Qt::LeftButton, Qt::NoModifier, QPoint(8, 16));
    QCOMPARE(changedSpy.count(), 1);

    popup.openBasis(SageSalesMetric::Revenue, afterRefund, false);
    QTest::mouseClick(&popup.shippingFeeCheck(), Qt::LeftButton, Qt::NoModifier, QPoint(8, 16));
    QCOMPARE(changedSpy.count(), 2);
    const SageSalesBasis afterShippingFee = changedSpy.at(1).at(0).value<SageSalesBasis>();
    QCOMPARE(afterShippingFee.m_isRefundDeducted, false);
    QCOMPARE(afterShippingFee.m_isShippingFeeIncluded, false);
    popup.close();
}

void SageSalesBasisPopupTest::escapeClosesPopup()
{
    QWidget host;
    SageSalesBasisPopup popup(&host);
    QSignalSpy closedSpy(&popup, &SageSalesBasisPopup::closed);
    popup.openBasis(SageSalesMetric::Revenue, SageSalesBasis{}, false);
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    QTest::keyClick(&popup, Qt::Key_Escape);

    QVERIFY(!popup.isVisible());
    QCOMPARE(closedSpy.count(), 1);
}

void SageSalesBasisPopupTest::outsideClickClosesPopup()
{
    QWidget host;
    SageSalesBasisPopup popup(&host);
    QSignalSpy closedSpy(&popup, &SageSalesBasisPopup::closed);
    QSignalSpy changedSpy(&popup, &SageSalesBasisPopup::basisChanged);
    popup.openBasis(SageSalesMetric::Revenue, SageSalesBasis{}, false);
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    QTest::mouseClick(&popup, Qt::LeftButton, Qt::NoModifier, QPoint(-10, -10));

    QTRY_VERIFY(!popup.isVisible());
    QCOMPARE(closedSpy.count(), 1);
    QCOMPARE(changedSpy.count(), 0);
}

void SageSalesBasisPopupTest::drawsSixteenPixelBoxesAndPlaceholderBlockedText()
{
    QWidget host;
    SageSalesBasisPopup popup(&host);
    popup.openBasis(SageSalesMetric::AverageOrderValue, makeBasis(true, true), false);
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    const QImage image = popup.grab().toImage();

    QCOMPARE(image.pixelColor(0, 0), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(299, 125), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(5, 5), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(17, 17), QColor(154, 107, 63));
    QCOMPARE(image.pixelColor(32, 32), QColor(154, 107, 63));
    QCOMPARE(image.pixelColor(16, 24), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(33, 24), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(24, 16), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(24, 33), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(17, 80), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(32, 80), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(24, 73), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(24, 88), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(24, 80), QColor(255, 255, 255));

    const QColor placeholder(180, 171, 160);
    const QColor enabledText = darkestColor(image, QRect(41, 9, 242, 32));
    QVERIFY2(enabledText.lightness() < placeholder.lightness(), qPrintable(enabledText.name()));
    popup.close();

    SageSalesBasisPopup referencePopup(&host);
    referencePopup.openBasis(SageSalesMetric::Revenue, makeBasis(true, false), false);
    QPalette referencePalette = referencePopup.shippingFeeCheck().palette();
    referencePalette.setColor(QPalette::Active, QPalette::WindowText, placeholder);
    referencePalette.setColor(QPalette::Inactive, QPalette::WindowText, placeholder);
    referencePopup.shippingFeeCheck().setPalette(referencePalette);
    referencePopup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&referencePopup));
    const QImage referenceImage = referencePopup.grab().toImage();
    referencePopup.close();

    const QRect blockedTextArea(41, 65, 242, 32);
    QVERIFY(darkestColor(image, blockedTextArea) != QColor(255, 255, 255));
    QCOMPARE(image.copy(blockedTextArea), referenceImage.copy(blockedTextArea));
}

QTEST_MAIN(SageSalesBasisPopupTest)

#include "SageSalesBasisPopupTest.moc"
