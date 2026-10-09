#include "ui/widgets/SageComboItemDelegate.h"

#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QFontMetrics>
#include <QImage>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QString>
#include <QTest>

class SageComboItemDelegateTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void styleInstallsComboItemDelegate();
    void popupListShowsSevenItemsOf28Px();
    void popupListOpensBelowCombo();
    void selectedItemIsPrimaryAndBlockedItemIsPlaceholder();
    void comboFieldDrawsBorderLeftTextAndRightArrow();
    void comboFieldBorderIsPrimaryWhilePopupOpen();
    void comboWidthHintFitsWidestItemWithFieldPaddingAndArrow();
    void listItemTextUsesListFont();

private:
    static void fillHours(QComboBox& combo);
    static QColor darkestColor(const QImage& image, const QRect& rect);
};

void SageComboItemDelegateTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

void SageComboItemDelegateTest::fillHours(QComboBox& combo)
{
    for (int hour = 0; hour < 24; ++hour) {
        combo.addItem(QStringLiteral("%1:00").arg(hour, 2, 10, QLatin1Char('0')));
    }
    combo.resize(92, 32);
    combo.show();
}

QColor SageComboItemDelegateTest::darkestColor(const QImage& image, const QRect& rect)
{
    const QRect visibleRect = rect.intersected(image.rect());
    QColor darkest(Qt::white);
    for (int y = visibleRect.top(); y <= visibleRect.bottom(); ++y) {
        for (int x = visibleRect.left(); x <= visibleRect.right(); ++x) {
            if (image.pixelColor(x, y).lightness() < darkest.lightness()) {
                darkest = image.pixelColor(x, y);
            }
        }
    }
    return darkest;
}

void SageComboItemDelegateTest::styleInstallsComboItemDelegate()
{
    QComboBox combo;
    fillHours(combo);
    QVERIFY(QTest::qWaitForWindowExposed(&combo));

    QVERIFY(qobject_cast<SageComboItemDelegate*>(combo.itemDelegate()) != nullptr);
    QCOMPARE(combo.maxVisibleItems(), 7);
}

void SageComboItemDelegateTest::popupListShowsSevenItemsOf28Px()
{
    QComboBox combo;
    fillHours(combo);
    QVERIFY(QTest::qWaitForWindowExposed(&combo));

    combo.showPopup();
    QAbstractItemView* view = combo.view();
    QTRY_VERIFY(view->isVisible());

    QCOMPARE(view->visualRect(combo.model()->index(0, 0)).height(), 28);
    QCOMPARE(view->viewport()->height(), 7 * 28);
    combo.hidePopup();
}

void SageComboItemDelegateTest::popupListOpensBelowCombo()
{
    QComboBox combo;
    fillHours(combo);
    QVERIFY(QTest::qWaitForWindowExposed(&combo));

    combo.showPopup();
    QWidget* container = combo.view()->window();
    QTRY_VERIFY(container->isVisible());

    QCOMPARE(container->geometry().top(), combo.mapToGlobal(QPoint(0, 32)).y());
    QCOMPARE(container->geometry().left(), combo.mapToGlobal(QPoint(0, 0)).x());
    QCOMPARE(container->width(), 92);
    QCOMPARE(container->grab().toImage().pixelColor(0, 10), QColor(201, 191, 177));
    combo.hidePopup();
}

void SageComboItemDelegateTest::selectedItemIsPrimaryAndBlockedItemIsPlaceholder()
{
    QComboBox combo;
    fillHours(combo);
    QStandardItemModel* model = qobject_cast<QStandardItemModel*>(combo.model());
    QVERIFY(model != nullptr);
    model->item(5)->setEnabled(false);
    combo.setCurrentIndex(4);
    QVERIFY(QTest::qWaitForWindowExposed(&combo));

    combo.showPopup();
    QAbstractItemView* view = combo.view();
    QTRY_VERIFY(view->isVisible());
    const QImage image = view->viewport()->grab().toImage();

    const QRect selectedRow = view->visualRect(combo.model()->index(4, 0));
    QCOMPARE(image.pixelColor(selectedRow.left() + 2, selectedRow.center().y()), QColor(154, 107, 63));

    const QRect blockedRow = view->visualRect(combo.model()->index(5, 0));
    QCOMPARE(image.pixelColor(blockedRow.left() + 2, blockedRow.center().y()), QColor(255, 255, 255));
    QVERIFY(darkestColor(image, blockedRow).lightness() >= QColor(180, 171, 160).lightness());

    const QRect normalRow = view->visualRect(combo.model()->index(3, 0));
    QCOMPARE(image.pixelColor(normalRow.left() + 2, normalRow.center().y()), QColor(255, 255, 255));
    QVERIFY(darkestColor(image, normalRow).lightness() < QColor(180, 171, 160).lightness());
    combo.hidePopup();
}

void SageComboItemDelegateTest::comboFieldDrawsBorderLeftTextAndRightArrow()
{
    QComboBox combo;
    fillHours(combo);
    QVERIFY(QTest::qWaitForWindowExposed(&combo));

    QCOMPARE(combo.sizeHint().height(), 32);
    const QImage image = combo.grab().toImage();
    QCOMPARE(image.pixelColor(0, 10), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(91, 10), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(10, 0), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(10, 31), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(5, 16), QColor(248, 246, 241));

    const QRect leftPad(1, 1, 10, 30);
    QCOMPARE(darkestColor(image, leftPad), QColor(248, 246, 241));
    QVERIFY(darkestColor(image, QRect(11, 1, 30, 30)).lightness() < QColor(180, 171, 160).lightness());

    QCOMPARE(image.pixelColor(76, 14), QColor(154, 107, 63));
    const QRect rightPad(81, 1, 10, 30);
    QCOMPARE(darkestColor(image, rightPad), QColor(248, 246, 241));
}

void SageComboItemDelegateTest::comboFieldBorderIsPrimaryWhilePopupOpen()
{
    QComboBox combo;
    fillHours(combo);
    QVERIFY(QTest::qWaitForWindowExposed(&combo));

    combo.showPopup();
    QTRY_VERIFY(combo.view()->isVisible());
    QCOMPARE(combo.grab().toImage().pixelColor(0, 10), QColor(154, 107, 63));

    combo.hidePopup();
    QTRY_VERIFY(!combo.view()->isVisible());
    QCOMPARE(combo.grab().toImage().pixelColor(0, 10), QColor(220, 214, 205));
}

void SageComboItemDelegateTest::comboWidthHintFitsWidestItemWithFieldPaddingAndArrow()
{
    QComboBox combo;
    combo.addItem(QStringLiteral("14:00"));
    combo.addItem(QStringLiteral("현재 14:32"));
    combo.show();
    QVERIFY(QTest::qWaitForWindowExposed(&combo));

    const int widestText = QFontMetrics(combo.font()).boundingRect(QStringLiteral("현재 14:32")).width();
    QCOMPARE(combo.sizeHint().width(), 1 + 10 + widestText + 9 + 10 + 1);
}

void SageComboItemDelegateTest::listItemTextUsesListFont()
{
    QComboBox combo;
    fillHours(combo);
    QVERIFY(QTest::qWaitForWindowExposed(&combo));

    combo.showPopup();
    QAbstractItemView* view = combo.view();
    QTRY_VERIFY(view->isVisible());
    const QImage image = view->viewport()->grab().toImage();
    const QRect row = view->visualRect(combo.model()->index(3, 0)).intersected(image.rect());
    int left = row.right();
    int right = row.left();
    for (int y = row.top(); y <= row.bottom(); ++y) {
        for (int x = row.left(); x <= row.right(); ++x) {
            if (image.pixelColor(x, y) != QColor(255, 255, 255)) {
                left = qMin(left, x);
                right = qMax(right, x);
            }
        }
    }
    const int expectedWidth =
        QFontMetrics(SageFontCatalog::font(SageFontRole::List)).tightBoundingRect(QStringLiteral("03:00")).width();
    QVERIFY2(qAbs(right - left + 1 - expectedWidth) <= 1,
             qPrintable(QStringLiteral("drawn %1, expected %2").arg(right - left + 1).arg(expectedWidth)));
    combo.hidePopup();
}

QTEST_MAIN(SageComboItemDelegateTest)

#include "SageComboItemDelegateTest.moc"
