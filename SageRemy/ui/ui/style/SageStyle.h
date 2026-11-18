#pragma once

#include <QColor>
#include <QFont>
#include <QIcon>
#include <QPalette>
#include <QProxyStyle>
#include <QRect>
#include <QSize>

class QPainter;
class QStyleOption;
class QStyleOptionButton;
class QStyleOptionComplex;
class QTabBar;
class QWidget;

class SageStyle : public QProxyStyle
{
    Q_OBJECT

public:
    SageStyle();

    QPalette standardPalette() const override;
    void polish(QWidget* widget) override;
    using QProxyStyle::polish;
    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                       const QWidget* widget = nullptr) const override;
    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget = nullptr) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex* option, QPainter* painter,
                            const QWidget* widget = nullptr) const override;
    int pixelMetric(PixelMetric metric, const QStyleOption* option = nullptr,
                    const QWidget* widget = nullptr) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& contentsSize,
                           const QWidget* widget = nullptr) const override;
    QRect subElementRect(SubElement element, const QStyleOption* option,
                         const QWidget* widget = nullptr) const override;
    QRect subControlRect(ComplexControl control, const QStyleOptionComplex* option, SubControl subControl,
                         const QWidget* widget = nullptr) const override;
    int styleHint(StyleHint hint, const QStyleOption* option = nullptr, const QWidget* widget = nullptr,
                  QStyleHintReturn* returnData = nullptr) const override;
    QIcon standardIcon(StandardPixmap standardIcon, const QStyleOption* option = nullptr,
                       const QWidget* widget = nullptr) const override;

private:
    static bool isPrimaryButton(const QWidget* widget);
    static bool isGhostButton(const QStyleOption* option, const QWidget* widget);
    static bool isLinkButton(const QWidget* widget);
    static QFont linkButtonFont();
    static QSize linkButtonSize(const QStyleOptionButton& option);
    static void drawLinkButtonLabel(const QStyleOptionButton& option, QPainter* painter);
    static QColor surfaceColor(const QStyleOption* option, const QWidget* widget);
    static int secondaryButtonWidth(const QStyleOptionButton& option);
    static void drawPushButtonIconLabel(const QStyleOptionButton& option, QPainter* painter, const QColor& textColor);
    static bool isPopupCheckBox(const QWidget* widget);
    static int checkBoxSize(const QWidget* widget);
    static void drawCheckIndicator(const QStyleOption* option, QPainter* painter, int boxSize);
    static void drawComboBox(const QStyleOptionComplex* option, QPainter* painter);
    static QRect comboArrowRect(const QRect& comboRect);
    static void drawComboMenuItem(const QStyleOption* option, QPainter* painter);
    static void drawPushButtonPanel(const QStyleOption* option, QPainter* painter, const QWidget* widget);
    static void drawToolButtonPanel(const QStyleOption* option, QPainter* painter);
    static void drawTabShape(const QStyleOption* option, QPainter* painter);
    static void drawTabLabel(const QStyleOption* option, QPainter* painter);
    static int uniformTabWidth(const QTabBar& tabBar);
    static void drawLineEditPanel(const QStyleOption* option, QPainter* painter, const QWidget* widget);
    static void drawLineEditFrame(const QStyleOption* option, QPainter* painter, const QWidget* widget);
    static void drawProgressBar(const QStyleOption* option, QPainter* painter);
    static void drawHeaderSection(const QRect& rect, QPainter* painter);
    static void drawHeaderLabel(const QStyleOption* option, QPainter* painter);
    static QColor pushButtonTextColor(const QStyleOption* option, const QWidget* widget);
    static void polishComboBox(QWidget* widget);
    static bool isComboPopupFrame(const QWidget* widget);
    static void polishSurface(QWidget* widget);
    static void polishLabel(QWidget* widget);
    static void polishCheckBox(QWidget* widget);
    static void polishRawTextView(QWidget* widget);
    static void setTextColor(QWidget* widget, const QColor& color);
};
