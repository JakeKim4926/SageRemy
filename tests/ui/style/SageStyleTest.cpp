#include "ui/style/SageStyle.h"

#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageCheckBox.h"
#include "ui/widgets/SageLineEdit.h"

#include <QPainter>

#include <QCheckBox>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QImage>
#include <QObject>
#include <QPalette>
#include <QPushButton>
#include <QRect>
#include <QSize>
#include <QStyle>
#include <QStyleOptionButton>
#include <QStyleOptionTab>
#include <QTest>
#include <QtGlobal>

namespace {

constexpr int SAGE_TEST_TEXT_BLEND_TOLERANCE = 1;

}

class SageStyleTest : public QObject
{
    Q_OBJECT

private slots:
    void baseStyleIsFusion();
    void paletteUsesSageSdiColors();
    void pushButtonHeightIsFixed();
    void primaryButtonFollowsState();
    void disabledPrimaryButtonDrawsWhiteText();
    void secondaryButtonDrawsBorder();
    void disabledSecondaryButtonDrawsPlaceholderTextAndIcon();
    void secondaryIconButtonWidthFollowsDesignPadding();
    void secondaryTextButtonWidthFollowsDesignPadding();
    void flatButtonOptionWithoutWidgetDrawsGhostFaceWithOptionTextColor();
    void ghostButtonWidgetKeepsMutedText();
    void standardIconsAreDrawn();
    void messageIconHasTransparentBackground();
    void lineEditTextStartsAfterBorderAndPad();
    void readOnlyLineEditTextStartsAfterPanelPad();
    void tabLabelFollowsSelectionAndHover();
    void lineEditBorderFollowsFocusAndError();
    void activeLineEditDrawsPrimaryBorderWithoutFocus();
    void popupCheckBoxUsesLargerBoxAndWiderGap();
    void popupCheckBoxDrawsSixteenPixelBox();
    void disabledCheckBoxUsesPlaceholderTextColor();

private:
    static QColor faceColor(QPushButton& button);
    static int firstDarkColumn(const QImage& image, int fromColumn);
    static int lineEditTextStart(bool isReadOnly);
    static QColor darkestTabLabelColor(QStyle::State state);
    static QImage drawnFlatButton(const QStyle& style, const QStyleOptionButton& option);
    static QColor darkestColor(const QImage& image);
};

void SageStyleTest::baseStyleIsFusion()
{
    const SageStyle style;

    QCOMPARE(style.baseStyle()->name().compare(QStringLiteral("fusion"), Qt::CaseInsensitive), 0);
}

void SageStyleTest::paletteUsesSageSdiColors()
{
    const SageStyle style;

    const QPalette palette = style.standardPalette();

    QCOMPARE(palette.color(QPalette::Window), QColor(248, 246, 241));
    QCOMPARE(palette.color(QPalette::Base), QColor(255, 255, 255));
    QCOMPARE(palette.color(QPalette::AlternateBase), QColor(250, 248, 244));
    QCOMPARE(palette.color(QPalette::WindowText), QColor(47, 42, 36));
    QCOMPARE(palette.color(QPalette::Text), QColor(47, 42, 36));
    QCOMPARE(palette.color(QPalette::ButtonText), QColor(47, 42, 36));
    QCOMPARE(palette.color(QPalette::PlaceholderText), QColor(180, 171, 160));
    QCOMPARE(palette.color(QPalette::Button), QColor(255, 255, 255));
    QCOMPARE(palette.color(QPalette::Highlight), QColor(241, 227, 205));
    QCOMPARE(palette.color(QPalette::HighlightedText), QColor(47, 42, 36));
    QCOMPARE(palette.color(QPalette::Accent), QColor(154, 107, 63));
    QCOMPARE(palette.color(QPalette::Mid), QColor(220, 214, 205));
}

void SageStyleTest::pushButtonHeightIsFixed()
{
    SageStyle style;
    QPushButton button(QStringLiteral("확인"));
    button.setStyle(&style);

    QCOMPARE(button.sizeHint().height(), 32);
}

void SageStyleTest::primaryButtonFollowsState()
{
    SageStyle style;
    SageButton button(QStringLiteral("확인"));
    button.setStyle(&style);
    button.setVariant(SageButton::SageButtonVariant::Primary);

    QCOMPARE(faceColor(button), QColor(154, 107, 63));
    button.setDown(true);
    QCOMPARE(faceColor(button), QColor(118, 80, 42));
    button.setDown(false);
    button.setEnabled(false);
    QCOMPARE(faceColor(button), QColor(220, 214, 205));
}

void SageStyleTest::disabledPrimaryButtonDrawsWhiteText()
{
    SageStyle style;
    SageButton button(QStringLiteral("확인"));
    button.setStyle(&style);
    button.setVariant(SageButton::SageButtonVariant::Primary);
    button.setEnabled(false);
    button.resize(96, 32);

    const QImage image = button.grab().toImage();
    QColor lightest(Qt::black);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y).lightness() > lightest.lightness()) {
                lightest = image.pixelColor(x, y);
            }
        }
    }
    QCOMPARE(image.pixelColor(2, 2), QColor(220, 214, 205));
    const QColor white(255, 255, 255);
    QVERIFY2(qAbs(lightest.red() - white.red()) <= SAGE_TEST_TEXT_BLEND_TOLERANCE &&
                 qAbs(lightest.green() - white.green()) <= SAGE_TEST_TEXT_BLEND_TOLERANCE &&
                 qAbs(lightest.blue() - white.blue()) <= SAGE_TEST_TEXT_BLEND_TOLERANCE,
             qPrintable(lightest.name()));
    QCOMPARE(darkestColor(image), QColor(220, 214, 205));
}

void SageStyleTest::secondaryButtonDrawsBorder()
{
    SageStyle style;
    SageButton button(QStringLiteral("취소"));
    button.setStyle(&style);
    button.resize(button.sizeHint());

    const QImage image = button.grab().toImage();

    QCOMPARE(image.pixelColor(0, 0), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(1, 1), QColor(255, 255, 255));
}

void SageStyleTest::disabledSecondaryButtonDrawsPlaceholderTextAndIcon()
{
    SageStyle style;
    SageButton textButton(QStringLiteral("새로고침 중"));
    textButton.setStyle(&style);
    textButton.setEnabled(false);
    textButton.resize(120, 32);
    SageButton iconButton{QString()};
    iconButton.setStyle(&style);
    iconButton.setIcon(style.standardIcon(QStyle::SP_BrowserReload));
    iconButton.setEnabled(false);
    iconButton.resize(96, 32);

    const QImage textImage = textButton.grab().toImage();
    const QImage iconImage = iconButton.grab().toImage();

    QCOMPARE(textImage.pixelColor(0, 0), QColor(220, 214, 205));
    QCOMPARE(textImage.pixelColor(1, 1), QColor(248, 246, 241));
    QCOMPARE(darkestColor(textImage), QColor(180, 171, 160));
    QCOMPARE(darkestColor(iconImage), QColor(180, 171, 160));
}

void SageStyleTest::secondaryIconButtonWidthFollowsDesignPadding()
{
    SageStyle style;
    SageButton button(QStringLiteral("새로고침 중"));
    button.setStyle(&style);
    button.setIcon(style.standardIcon(QStyle::SP_BrowserReload));
    const int textWidth = QFontMetrics(button.font()).horizontalAdvance(QStringLiteral("새로고침 중"));

    QCOMPARE(button.sizeHint().width(), 1 + 12 + 15 + 6 + textWidth + 12 + 1);
    QCOMPARE(button.sizeHint().height(), 32);
}

void SageStyleTest::secondaryTextButtonWidthFollowsDesignPadding()
{
    SageStyle style;
    SageButton button(QStringLiteral("로그아웃"));
    button.setStyle(&style);
    const int textWidth = QFontMetrics(button.font()).horizontalAdvance(QStringLiteral("로그아웃"));

    QCOMPARE(button.sizeHint().width(), 1 + 12 + textWidth + 12 + 1);
    QCOMPARE(button.sizeHint().height(), 32);
}

void SageStyleTest::flatButtonOptionWithoutWidgetDrawsGhostFaceWithOptionTextColor()
{
    const SageStyle style;
    QStyleOptionButton option;
    option.features = QStyleOptionButton::Flat;
    option.text = QStringLiteral("I");
    option.rect = QRect(0, 0, 80, 60);
    option.palette.setColor(QPalette::Window, QColor(250, 248, 244));
    option.palette.setColor(QPalette::ButtonText, QColor(154, 107, 63));

    option.state = QStyle::State_Enabled | QStyle::State_Raised;
    const QImage raised = drawnFlatButton(style, option);
    QCOMPARE(raised.pixelColor(1, 1), QColor(250, 248, 244));
    QCOMPARE(darkestColor(raised), QColor(154, 107, 63));

    option.state = QStyle::State_Enabled | QStyle::State_Sunken;
    QCOMPARE(drawnFlatButton(style, option).pixelColor(1, 1), QColor(242, 238, 231));
}

void SageStyleTest::ghostButtonWidgetKeepsMutedText()
{
    SageStyle style;
    SageButton button(QStringLiteral("I"));
    button.setStyle(&style);
    button.setVariant(SageButton::SageButtonVariant::Ghost);
    QFont font = button.font();
    font.setPixelSize(40);
    font.setBold(true);
    button.setFont(font);
    QPalette palette = button.palette();
    palette.setColor(QPalette::ButtonText, QColor(154, 107, 63));
    button.setPalette(palette);
    button.resize(80, 60);

    QCOMPARE(darkestColor(button.grab().toImage()), QColor(110, 101, 91));
}

QImage SageStyleTest::drawnFlatButton(const QStyle& style, const QStyleOptionButton& option)
{
    QImage image(option.rect.size(), QImage::Format_RGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    QFont font = painter.font();
    font.setPixelSize(40);
    font.setBold(true);
    painter.setFont(font);
    style.drawPrimitive(QStyle::PE_PanelButtonCommand, &option, &painter, nullptr);
    style.drawControl(QStyle::CE_PushButtonLabel, &option, &painter, nullptr);
    painter.end();
    return image;
}

void SageStyleTest::standardIconsAreDrawn()
{
    const SageStyle style;

    QVERIFY(!style.standardIcon(QStyle::SP_TitleBarCloseButton).isNull());
    QVERIFY(!style.standardIcon(QStyle::SP_MessageBoxInformation).isNull());
    QVERIFY(!style.standardIcon(QStyle::SP_MessageBoxWarning).isNull());
    QVERIFY(!style.standardIcon(QStyle::SP_MessageBoxCritical).isNull());
}

void SageStyleTest::messageIconHasTransparentBackground()
{
    const SageStyle style;

    const QImage image = style.standardIcon(QStyle::SP_MessageBoxInformation).pixmap(QSize(22, 22), 1.0).toImage();

    QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
    QCOMPARE(image.pixelColor(11, 1).rgb(), QColor(154, 107, 63).rgb());
}

QColor SageStyleTest::faceColor(QPushButton& button)
{
    button.resize(button.sizeHint());
    const QImage image = button.grab().toImage();
    return image.pixelColor(1, 1);
}

void SageStyleTest::lineEditTextStartsAfterBorderAndPad()
{
    QCOMPARE(lineEditTextStart(false), 5);
}

void SageStyleTest::readOnlyLineEditTextStartsAfterPanelPad()
{
    QCOMPARE(lineEditTextStart(true), 11);
}

int SageStyleTest::lineEditTextStart(bool isReadOnly)
{
    SageStyle style;
    SageLineEdit edit;
    edit.setStyle(&style);
    edit.setReadOnly(isReadOnly);
    edit.setText(QStringLiteral("I"));
    edit.resize(200, 32);
    QImage plain(200, 32, QImage::Format_RGB32);
    plain.fill(Qt::white);
    QPainter painter(&plain);
    painter.setFont(edit.font());
    painter.setPen(Qt::black);
    painter.drawText(0, 20, QStringLiteral("I"));
    painter.end();
    return firstDarkColumn(edit.grab().toImage(), 2) - firstDarkColumn(plain, 0);
}

void SageStyleTest::lineEditBorderFollowsFocusAndError()
{
    SageStyle style;
    SageLineEdit edit;
    edit.setStyle(&style);
    edit.resize(200, 32);
    edit.show();
    QVERIFY(QTest::qWaitForWindowExposed(&edit));

    edit.activateWindow();
    edit.setFocus();
    QVERIFY(QTest::qWaitForWindowActive(&edit));
    QTRY_VERIFY(edit.hasFocus());
    QCOMPARE(edit.grab().toImage().pixelColor(0, 10), QColor(154, 107, 63));

    edit.clearFocus();
    QTRY_VERIFY(!edit.hasFocus());
    QCOMPARE(edit.grab().toImage().pixelColor(0, 10), QColor(220, 214, 205));

    edit.setFocus();
    QTRY_VERIFY(edit.hasFocus());

    edit.setVariant(SageLineEdit::SageLineEditVariant::Error);
    QCOMPARE(edit.grab().toImage().pixelColor(0, 10), QColor(184, 92, 74));
}

void SageStyleTest::activeLineEditDrawsPrimaryBorderWithoutFocus()
{
    SageStyle style;
    SageLineEdit edit;
    edit.setStyle(&style);
    edit.setReadOnly(true);
    edit.resize(100, 32);
    edit.show();
    QVERIFY(QTest::qWaitForWindowExposed(&edit));
    edit.clearFocus();
    QTRY_VERIFY(!edit.hasFocus());
    QCOMPARE(edit.grab().toImage().pixelColor(0, 10), QColor(220, 214, 205));

    edit.setVariant(SageLineEdit::SageLineEditVariant::Active);
    QCOMPARE(edit.grab().toImage().pixelColor(0, 10), QColor(154, 107, 63));
    QCOMPARE(edit.grab().toImage().pixelColor(10, 16), QColor(248, 246, 241));
}

void SageStyleTest::popupCheckBoxUsesLargerBoxAndWiderGap()
{
    SageStyle style;
    SageCheckBox popupCheck(SageCheckBox::SageCheckBoxVariant::Popup, QStringLiteral("배송비 포함"));
    QCheckBox listCheck(QStringLiteral("전체 선택"));

    QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorWidth, nullptr, &popupCheck), 16);
    QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorHeight, nullptr, &popupCheck), 16);
    QCOMPARE(style.pixelMetric(QStyle::PM_CheckBoxLabelSpacing, nullptr, &popupCheck), 8);
    QCOMPARE(style.pixelMetric(QStyle::PM_IndicatorWidth, nullptr, &listCheck), 14);
    QCOMPARE(style.pixelMetric(QStyle::PM_CheckBoxLabelSpacing, nullptr, &listCheck), 6);
}

void SageStyleTest::popupCheckBoxDrawsSixteenPixelBox()
{
    SageStyle style;
    SageCheckBox check(SageCheckBox::SageCheckBoxVariant::Popup, QStringLiteral("배송비 포함"));
    check.setStyle(&style);
    check.resize(160, 32);

    check.setChecked(true);
    QImage image = check.grab().toImage();
    QCOMPARE(image.pixelColor(0, 8), QColor(154, 107, 63));
    QCOMPARE(image.pixelColor(15, 23), QColor(154, 107, 63));
    QVERIFY(image.pixelColor(16, 16) != QColor(154, 107, 63));
    QVERIFY(image.pixelColor(8, 7) != QColor(154, 107, 63));
    QVERIFY(image.pixelColor(8, 24) != QColor(154, 107, 63));

    check.setChecked(false);
    image = check.grab().toImage();
    QCOMPARE(image.pixelColor(0, 16), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(15, 16), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(8, 8), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(8, 23), QColor(201, 191, 177));
    QCOMPARE(image.pixelColor(8, 16), QColor(255, 255, 255));
}

void SageStyleTest::disabledCheckBoxUsesPlaceholderTextColor()
{
    SageStyle style;
    SageCheckBox check(SageCheckBox::SageCheckBoxVariant::Popup, QStringLiteral("배송비 포함"));
    check.setStyle(&style);
    check.ensurePolished();

    QCOMPARE(check.palette().color(QPalette::Disabled, QPalette::WindowText), QColor(180, 171, 160));
    QCOMPARE(check.palette().color(QPalette::Active, QPalette::WindowText),
             QCheckBox().palette().color(QPalette::Active, QPalette::WindowText));
}

int SageStyleTest::firstDarkColumn(const QImage& image, int fromColumn)
{
    for (int x = fromColumn; x < image.width(); ++x) {
        for (int y = 2; y < image.height() - 2; ++y) {
            if (image.pixelColor(x, y).lightness() < 128) {
                return x;
            }
        }
    }
    return -1;
}

void SageStyleTest::tabLabelFollowsSelectionAndHover()
{
    const int normal = darkestTabLabelColor(QStyle::State_Enabled).lightness();
    const int hovered = darkestTabLabelColor(QStyle::State_Enabled | QStyle::State_MouseOver).lightness();
    const int selected = darkestTabLabelColor(QStyle::State_Enabled | QStyle::State_Selected).lightness();

    QVERIFY(normal >= QColor(122, 112, 100).lightness());
    QVERIFY(hovered >= QColor(47, 42, 36).lightness());
    QVERIFY(hovered < normal);
    QVERIFY(selected < normal);
}

QColor SageStyleTest::darkestTabLabelColor(QStyle::State state)
{
    const SageStyle style;
    QImage image(120, 39, QImage::Format_RGB32);
    image.fill(Qt::white);
    QStyleOptionTab option;
    option.rect = image.rect();
    option.text = QStringLiteral("결과");
    option.state = state;
    QPainter painter(&image);
    style.drawControl(QStyle::CE_TabBarTabLabel, &option, &painter);
    painter.end();
    return darkestColor(image);
}

QColor SageStyleTest::darkestColor(const QImage& image)
{
    QColor darkest(Qt::white);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (image.pixelColor(x, y).lightness() < darkest.lightness()) {
                darkest = image.pixelColor(x, y);
            }
        }
    }
    return darkest;
}

QTEST_MAIN(SageStyleTest)

#include "SageStyleTest.moc"
