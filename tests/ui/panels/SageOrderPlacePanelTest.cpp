#include "ui/panels/SageOrderPlacePanel.h"

#include "core/dashboard/SageCafe24OrderPlaceSettingDto.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageCheckBox.h"

#include <QApplication>
#include <QLabel>
#include <QList>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QStringList>
#include <QTest>

class SageOrderPlacePanelTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void showsOwnMallAndMarketPlusTexts();
    void checksStartFromSetting();
    void notesFollowLinkedMalls_data();
    void notesFollowLinkedMalls();
    void reloadHintShowsOnlyWhenFetchedSalesAndChanged();
    void reloadHintStaysHiddenWithoutFetchedSales();

private:
    static SageCheckBox* checkBox(const SageOrderPlacePanel& panel, const QString& text);
    static QLabel* label(const SageOrderPlacePanel& panel, const QString& text);
    static QStringList labelTexts(const SageOrderPlacePanel& panel);
    static SageCafe24OrderPlaceSettingDto orderPlaceSetting(bool hasFetchedSales);
};

void SageOrderPlacePanelTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

SageCheckBox* SageOrderPlacePanelTest::checkBox(const SageOrderPlacePanel& panel, const QString& text)
{
    const QList<SageCheckBox*> checkBoxes = panel.findChildren<SageCheckBox*>();
    for (SageCheckBox* candidate : checkBoxes) {
        if (candidate->text() == text) {
            return candidate;
        }
    }
    return nullptr;
}

QLabel* SageOrderPlacePanelTest::label(const SageOrderPlacePanel& panel, const QString& text)
{
    const QList<QLabel*> labels = panel.findChildren<QLabel*>();
    for (QLabel* candidate : labels) {
        if (candidate->text() == text) {
            return candidate;
        }
    }
    return nullptr;
}

QStringList SageOrderPlacePanelTest::labelTexts(const SageOrderPlacePanel& panel)
{
    QStringList texts;
    const QList<QLabel*> labels = panel.findChildren<QLabel*>();
    for (const QLabel* candidate : labels) {
        texts.append(candidate->text());
    }
    return texts;
}

SageCafe24OrderPlaceSettingDto SageOrderPlacePanelTest::orderPlaceSetting(bool hasFetchedSales)
{
    SageCafe24OrderPlaceSettingDto setting;
    setting.m_isNaverLinked = true;
    setting.m_isCoupangLinked = true;
    setting.m_hasFetchedSales = hasFetchedSales;
    return setting;
}

void SageOrderPlacePanelTest::showsOwnMallAndMarketPlusTexts()
{
    const SageOrderPlacePanel panel(orderPlaceSetting(false), QStringLiteral("CAFE24"));

    const QStringList texts = labelTexts(panel);
    for (const QString& text :
         {QStringLiteral("자사몰 주문은 항상 넣습니다"), QStringLiteral("PC · 모바일웹 · 모바일앱 · 네이버페이 결제"),
          QStringLiteral("마켓플러스로 들어온 주문"),
          QStringLiteral("11번가 · G마켓 · 옥션 · 인터파크 · SageRemy가 따로 받지 않는 곳"),
          QStringLiteral("창을 닫으면 받아 둔 CAFE24 매출을 지우고 새 기준으로 다시 받습니다")}) {
        QVERIFY2(texts.contains(text), qPrintable(text));
    }
    QCOMPARE(panel.findChildren<SageCheckBox*>().size(), 3);
    for (const QString& text :
         {QStringLiteral("스마트스토어"), QStringLiteral("쿠팡"), QStringLiteral("그 밖의 마켓")}) {
        QVERIFY2(checkBox(panel, text) != nullptr, qPrintable(text));
    }
    QVERIFY(panel.orderPlaces() == SageCafe24OrderPlaces{});
}

void SageOrderPlacePanelTest::checksStartFromSetting()
{
    SageCafe24OrderPlaceSettingDto setting = orderPlaceSetting(true);
    setting.m_places.m_isSmartstoreIncluded = true;
    setting.m_places.m_isOtherMarketIncluded = false;

    const SageOrderPlacePanel panel(setting, QStringLiteral("CAFE24"));

    QCOMPARE(checkBox(panel, QStringLiteral("스마트스토어"))->isChecked(), true);
    QCOMPARE(checkBox(panel, QStringLiteral("쿠팡"))->isChecked(), false);
    QCOMPARE(checkBox(panel, QStringLiteral("그 밖의 마켓"))->isChecked(), false);
    QVERIFY(panel.orderPlaces() == setting.m_places);
}

void SageOrderPlacePanelTest::notesFollowLinkedMalls_data()
{
    QTest::addColumn<bool>("isNaverLinked");
    QTest::addColumn<bool>("isCoupangLinked");
    QTest::addColumn<QString>("smartstoreNote");
    QTest::addColumn<QString>("coupangNote");

    QTest::newRow("both linked") << true << true << QStringLiteral("네이버 칸에서 이미 받고 있어 켜면 두 번 셉니다")
                                 << QStringLiteral("쿠팡 칸에서 이미 받고 있어 켜면 두 번 셉니다");
    QTest::newRow("only naver linked") << true << false
                                       << QStringLiteral("네이버 칸에서 이미 받고 있어 켜면 두 번 셉니다")
                                       << QStringLiteral("쿠팡을 따로 연동하지 않았다면 켜도 됩니다");
    QTest::newRow("only coupang linked") << false << true
                                         << QStringLiteral("네이버를 따로 연동하지 않았다면 켜도 됩니다")
                                         << QStringLiteral("쿠팡 칸에서 이미 받고 있어 켜면 두 번 셉니다");
    QTest::newRow("none linked") << false << false << QStringLiteral("네이버를 따로 연동하지 않았다면 켜도 됩니다")
                                 << QStringLiteral("쿠팡을 따로 연동하지 않았다면 켜도 됩니다");
}

void SageOrderPlacePanelTest::notesFollowLinkedMalls()
{
    QFETCH(bool, isNaverLinked);
    QFETCH(bool, isCoupangLinked);
    QFETCH(QString, smartstoreNote);
    QFETCH(QString, coupangNote);
    SageCafe24OrderPlaceSettingDto setting = orderPlaceSetting(false);
    setting.m_isNaverLinked = isNaverLinked;
    setting.m_isCoupangLinked = isCoupangLinked;

    const SageOrderPlacePanel panel(setting, QStringLiteral("CAFE24"));

    const QStringList texts = labelTexts(panel);
    QVERIFY(texts.contains(smartstoreNote));
    QVERIFY(texts.contains(coupangNote));
    QCOMPARE(texts.filter(QStringLiteral("네이버 칸")).size() + texts.filter(QStringLiteral("네이버를")).size(), 1);
    QCOMPARE(texts.filter(QStringLiteral("쿠팡 칸")).size() + texts.filter(QStringLiteral("쿠팡을")).size(), 1);
}

void SageOrderPlacePanelTest::reloadHintShowsOnlyWhenFetchedSalesAndChanged()
{
    SageOrderPlacePanel panel(orderPlaceSetting(true), QStringLiteral("CAFE24"));
    panel.show();
    const QLabel* hintLabel =
        label(panel, QStringLiteral("창을 닫으면 받아 둔 CAFE24 매출을 지우고 새 기준으로 다시 받습니다"));
    QVERIFY(hintLabel != nullptr);
    QSignalSpy visibilitySpy(&panel, &SageOrderPlacePanel::reloadHintVisibilityChanged);
    const int closedHeight = panel.sizeHint().height();
    QVERIFY(!hintLabel->isVisibleTo(&panel));

    checkBox(panel, QStringLiteral("스마트스토어"))->click();

    QVERIFY(hintLabel->isVisibleTo(&panel));
    QCOMPARE(visibilitySpy.count(), 1);
    QCOMPARE(panel.sizeHint().height(), closedHeight + 24);

    checkBox(panel, QStringLiteral("쿠팡"))->click();
    QVERIFY(hintLabel->isVisibleTo(&panel));
    QCOMPARE(visibilitySpy.count(), 1);

    checkBox(panel, QStringLiteral("스마트스토어"))->click();
    checkBox(panel, QStringLiteral("쿠팡"))->click();

    QVERIFY(!hintLabel->isVisibleTo(&panel));
    QCOMPARE(visibilitySpy.count(), 2);
    QCOMPARE(panel.sizeHint().height(), closedHeight);

    checkBox(panel, QStringLiteral("그 밖의 마켓"))->click();
    QVERIFY(hintLabel->isVisibleTo(&panel));
    QCOMPARE(visibilitySpy.count(), 3);
}

void SageOrderPlacePanelTest::reloadHintStaysHiddenWithoutFetchedSales()
{
    SageOrderPlacePanel panel(orderPlaceSetting(false), QStringLiteral("CAFE24"));
    panel.show();
    QSignalSpy visibilitySpy(&panel, &SageOrderPlacePanel::reloadHintVisibilityChanged);

    checkBox(panel, QStringLiteral("스마트스토어"))->click();
    checkBox(panel, QStringLiteral("그 밖의 마켓"))->click();

    const QLabel* hintLabel =
        label(panel, QStringLiteral("창을 닫으면 받아 둔 CAFE24 매출을 지우고 새 기준으로 다시 받습니다"));
    QVERIFY(hintLabel != nullptr);
    QVERIFY(!hintLabel->isVisibleTo(&panel));
    QCOMPARE(visibilitySpy.count(), 0);
}

QTEST_MAIN(SageOrderPlacePanelTest)

#include "SageOrderPlacePanelTest.moc"
