#include "ui/widgets/SageSalesPeriodBar.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageDateRangeCalendar.h"
#include "ui/widgets/SageDateRangePopup.h"
#include "ui/widgets/SageFilterPillBar.h"
#include "ui/widgets/SageHourRangePopup.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SagePeriodField.h"

#include <QAbstractItemModel>
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QFontMetrics>
#include <QImage>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QSignalSpy>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>
#include <QWidget>
#include <QtGlobal>

struct SagePeriodChange
{
    SageSalesPeriod m_period = SageSalesPeriod::RecentMonth;
    SageSalesPeriodRange m_range{};
};

class SageSalesPeriodBarTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void clicksPickStartThenEndAndThirdStartsAgain();
    void earlierSecondClickSwapsDates();
    void futureDatesAreBlocked();
    void startOnlyBlocksDatesOutsideOneYear();
    void leapYearAllowsThreeHundredSixtySixDays();
    void blockedDateClickIsIgnored();
    void nextMonthStopsAtCurrentMonth();
    void calendarDrawsEdgesBetweenAndToday();
    void hintFollowsDraftState();
    void confirmDisabledUntilEndPicked();
    void escapeCancelsPopup();
    void enterConfirmsPopup();
    void outsideClickCancelsPopup();
    void customPillOpensPopupWithPreviousRange();
    void customPillAfterTodayPreselectsToday();
    void cancelRestoresPreviousPillWithoutSignal();
    void confirmEmitsCustomPeriod();
    void otherPillEmitsImmediately();
    void hourPopupListsHoursAndBlocksFuture();
    void hourPopupListsEachTimeOnce_data();
    void hourPopupListsEachTimeOnce();
    void hourPopupWidensToFitEndComboText();
    void hourPopupConfirmEmitsToday();
    void popupOpensBelowFieldLeft();
    void popupAlignsToFieldRightWhenWindowIsNarrow();
    void hourPopupAlignsToFieldRightWithFittedWidth();
    void openFieldDrawsPrimaryBorder();

private:
    static QPoint pillCenter(SageSalesPeriodBar& bar, SageSalesPeriod period);
    static void clickDate(SageDateRangeCalendar& calendar, const QDate& date);
    static void showCalendar(SageDateRangeCalendar& calendar, const QDate& firstDate, const QDate& lastDate);
    static QString findLabelText(QWidget& parent, const QString& prefix);
    static int layoutWidth(const QWidget& widget);
    static int labelLayoutWidth(QWidget& parent, const QString& text);
    static QDateTime designNow();
};

namespace {

class SagePeriodBarHost : public QWidget
{
    Q_OBJECT

public:
    explicit SagePeriodBarHost(int width)
        : m_bar(this)
    {
        resize(width, 100);
        m_bar.setFixedNow(QDateTime(QDate(2026, 10, 7), QTime(14, 32)));
        m_bar.setGeometry(24, 20, width - 48, 32);
        QObject::connect(
            &m_bar, &SageSalesPeriodBar::periodChanged, &m_bar,
            [this](SageSalesPeriod period, const SageSalesPeriodRange& range) { m_changes.append({period, range}); });
    }

    SageSalesPeriodBar m_bar;
    QList<SagePeriodChange> m_changes{};
};

}

void SageSalesPeriodBarTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
    QApplication::setFont(SageFontCatalog::font(SageFontRole::Body));
}

int SageSalesPeriodBarTest::layoutWidth(const QWidget& widget)
{
    return qMax(widget.sizeHint().width(), widget.minimumWidth());
}

int SageSalesPeriodBarTest::labelLayoutWidth(QWidget& parent, const QString& text)
{
    const QList<SageLabel*> labels = parent.findChildren<SageLabel*>();
    for (const SageLabel* label : labels) {
        if (label->text() == text) {
            return layoutWidth(*label);
        }
    }
    return 0;
}

QDateTime SageSalesPeriodBarTest::designNow()
{
    return {QDate(2026, 10, 7), QTime(14, 32)};
}

QPoint SageSalesPeriodBarTest::pillCenter(SageSalesPeriodBar& bar, SageSalesPeriod period)
{
    const QStringList labels = {QStringLiteral("오늘"), QStringLiteral("최근 7일"), QStringLiteral("최근 30일"),
                                QStringLiteral("직접 지정")};
    const QFontMetrics metrics(SageFontCatalog::font(SageFontRole::Caption));
    int left = 0;
    const int target = static_cast<int>(SAGE_SALES_PERIODS.indexOf(period));
    for (int index = 0; index < target; ++index) {
        left += metrics.horizontalAdvance(labels.at(index)) + 26 + 8;
    }
    const int width = metrics.horizontalAdvance(labels.at(target)) + 26;
    return {left + width / 2, bar.pillBar().height() / 2};
}

void SageSalesPeriodBarTest::clickDate(SageDateRangeCalendar& calendar, const QDate& date)
{
    const QRect cell = calendar.dateCellRect(date);
    QVERIFY(cell.isValid());
    QTest::mouseClick(&calendar, Qt::LeftButton, Qt::NoModifier, cell.center());
}

void SageSalesPeriodBarTest::showCalendar(SageDateRangeCalendar& calendar, const QDate& firstDate,
                                          const QDate& lastDate)
{
    calendar.setToday(QDate(2026, 10, 7));
    calendar.setDraftRange(firstDate, lastDate);
    calendar.resize(526, calendar.sizeHint().height());
    calendar.show();
    QVERIFY(QTest::qWaitForWindowExposed(&calendar));
}

QString SageSalesPeriodBarTest::findLabelText(QWidget& parent, const QString& prefix)
{
    const QList<SageLabel*> labels = parent.findChildren<SageLabel*>();
    for (const SageLabel* label : labels) {
        if (label->text().startsWith(prefix)) {
            return label->text();
        }
    }
    return {};
}

void SageSalesPeriodBarTest::clicksPickStartThenEndAndThirdStartsAgain()
{
    SageDateRangeCalendar calendar;
    showCalendar(calendar, QDate(2026, 9, 7), QDate(2026, 10, 6));

    clickDate(calendar, QDate(2026, 9, 15));
    QCOMPARE(calendar.draftFirstDate(), QDate(2026, 9, 15));
    QVERIFY(!calendar.draftLastDate().isValid());

    clickDate(calendar, QDate(2026, 9, 20));
    QCOMPARE(calendar.draftFirstDate(), QDate(2026, 9, 15));
    QCOMPARE(calendar.draftLastDate(), QDate(2026, 9, 20));

    clickDate(calendar, QDate(2026, 10, 2));
    QCOMPARE(calendar.draftFirstDate(), QDate(2026, 10, 2));
    QVERIFY(!calendar.draftLastDate().isValid());
}

void SageSalesPeriodBarTest::earlierSecondClickSwapsDates()
{
    SageDateRangeCalendar calendar;
    showCalendar(calendar, QDate(2026, 9, 7), QDate(2026, 10, 6));

    clickDate(calendar, QDate(2026, 10, 2));
    clickDate(calendar, QDate(2026, 9, 10));
    QCOMPARE(calendar.draftFirstDate(), QDate(2026, 9, 10));
    QCOMPARE(calendar.draftLastDate(), QDate(2026, 10, 2));
}

void SageSalesPeriodBarTest::futureDatesAreBlocked()
{
    SageDateRangeCalendar calendar;
    showCalendar(calendar, QDate(2026, 9, 7), QDate(2026, 10, 6));

    QVERIFY(!calendar.isDateBlocked(QDate(2026, 10, 7)));
    QVERIFY(calendar.isDateBlocked(QDate(2026, 10, 8)));
    QVERIFY(calendar.isDateBlocked(QDate(2026, 10, 31)));
}

void SageSalesPeriodBarTest::startOnlyBlocksDatesOutsideOneYear()
{
    SageDateRangeCalendar calendar;
    showCalendar(calendar, QDate(2026, 3, 10), QDate());

    QVERIFY(!calendar.isDateBlocked(QDate(2025, 3, 11)));
    QVERIFY(calendar.isDateBlocked(QDate(2025, 3, 10)));
    QVERIFY(!calendar.isDateBlocked(QDate(2026, 10, 7)));

    showCalendar(calendar, QDate(2025, 3, 10), QDate());
    QVERIFY(!calendar.isDateBlocked(QDate(2026, 3, 9)));
    QVERIFY(calendar.isDateBlocked(QDate(2026, 3, 10)));
}

void SageSalesPeriodBarTest::leapYearAllowsThreeHundredSixtySixDays()
{
    SageDateRangeCalendar calendar;
    showCalendar(calendar, QDate(2023, 12, 5), QDate());

    QVERIFY(!calendar.isDateBlocked(QDate(2024, 12, 4)));
    QVERIFY(calendar.isDateBlocked(QDate(2024, 12, 5)));
    QVERIFY(!calendar.isDateBlocked(QDate(2022, 12, 6)));
    QVERIFY(calendar.isDateBlocked(QDate(2022, 12, 5)));
    QCOMPARE(QDate(2023, 12, 5).daysTo(QDate(2024, 12, 4)) + 1, 366);
}

void SageSalesPeriodBarTest::blockedDateClickIsIgnored()
{
    SageDateRangeCalendar calendar;
    showCalendar(calendar, QDate(2026, 9, 7), QDate(2026, 10, 6));
    QSignalSpy changedSpy(&calendar, &SageDateRangeCalendar::draftRangeChanged);

    clickDate(calendar, QDate(2026, 10, 9));
    QCOMPARE(changedSpy.count(), 0);
    QCOMPARE(calendar.draftFirstDate(), QDate(2026, 9, 7));
    QCOMPARE(calendar.draftLastDate(), QDate(2026, 10, 6));
}

void SageSalesPeriodBarTest::nextMonthStopsAtCurrentMonth()
{
    SageDateRangeCalendar calendar;
    showCalendar(calendar, QDate(2026, 8, 3), QDate(2026, 8, 20));
    QCOMPARE(calendar.rightMonth(), QDate(2026, 8, 1));
    QVERIFY(calendar.canShowNextMonth());

    QTest::mouseClick(&calendar, Qt::LeftButton, Qt::NoModifier, calendar.nextMonthButtonRect().center());
    QTest::mouseClick(&calendar, Qt::LeftButton, Qt::NoModifier, calendar.nextMonthButtonRect().center());
    QCOMPARE(calendar.rightMonth(), QDate(2026, 10, 1));
    QVERIFY(!calendar.canShowNextMonth());

    QTest::mouseClick(&calendar, Qt::LeftButton, Qt::NoModifier, calendar.nextMonthButtonRect().center());
    QCOMPARE(calendar.rightMonth(), QDate(2026, 10, 1));

    QTest::mouseClick(&calendar, Qt::LeftButton, Qt::NoModifier, calendar.previousMonthButtonRect().center());
    QCOMPARE(calendar.rightMonth(), QDate(2026, 9, 1));
}

void SageSalesPeriodBarTest::calendarDrawsEdgesBetweenAndToday()
{
    SageDateRangeCalendar calendar;
    showCalendar(calendar, QDate(2026, 9, 23), QDate(2026, 10, 6));
    const QImage image = calendar.grab().toImage();

    const QRect firstCell = calendar.dateCellRect(QDate(2026, 9, 23));
    QCOMPARE(firstCell.size(), QSize(36, 32));
    QCOMPARE(image.pixelColor(firstCell.left() + 2, firstCell.top() + 2), QColor(154, 107, 63));
    const QRect betweenCell = calendar.dateCellRect(QDate(2026, 9, 30));
    QCOMPARE(image.pixelColor(betweenCell.left() + 2, betweenCell.top() + 2), QColor(241, 227, 205));
    const QRect todayCell = calendar.dateCellRect(QDate(2026, 10, 7));
    QCOMPARE(image.pixelColor(todayCell.left(), todayCell.center().y()), QColor(154, 107, 63));
    QCOMPARE(image.pixelColor(todayCell.left() + 2, todayCell.top() + 2), QColor(255, 255, 255));
}

void SageSalesPeriodBarTest::hintFollowsDraftState()
{
    QWidget host;
    SageDateRangePopup popup(&host);
    popup.openRange(QDate(2026, 9, 23), QDate(2026, 10, 6), QDate(2026, 10, 7));
    QCOMPARE(findLabelText(popup, QStringLiteral("14일")),
             QStringLiteral("14일 선택 · 최대 365일 (윤년 포함 시 366일)"));

    popup.openRange(QDate(2023, 12, 5), QDate(), QDate(2026, 10, 7));
    QCOMPARE(findLabelText(popup, QStringLiteral("종료일")),
             QStringLiteral("종료일을 고르세요 — 최대 366일 (2022.12.06 ~ 2024.12.04)"));
}

void SageSalesPeriodBarTest::confirmDisabledUntilEndPicked()
{
    QWidget host;
    SageDateRangePopup popup(&host);
    popup.openRange(QDate(2023, 12, 5), QDate(), QDate(2026, 10, 7));
    QVERIFY(!popup.canConfirm());

    popup.openRange(QDate(2026, 9, 23), QDate(2026, 10, 6), QDate(2026, 10, 7));
    QVERIFY(popup.canConfirm());
}

void SageSalesPeriodBarTest::escapeCancelsPopup()
{
    QWidget host;
    SageDateRangePopup popup(&host);
    QSignalSpy canceledSpy(&popup, &SageDateRangePopup::canceled);
    QSignalSpy acceptedSpy(&popup, &SageDateRangePopup::rangeAccepted);
    popup.openRange(QDate(2026, 9, 23), QDate(2026, 10, 6), QDate(2026, 10, 7));
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    QTest::keyClick(&popup, Qt::Key_Escape);
    QVERIFY(!popup.isVisible());
    QCOMPARE(canceledSpy.count(), 1);
    QCOMPARE(acceptedSpy.count(), 0);
}

void SageSalesPeriodBarTest::enterConfirmsPopup()
{
    QWidget host;
    SageDateRangePopup popup(&host);
    QSignalSpy canceledSpy(&popup, &SageDateRangePopup::canceled);
    QSignalSpy acceptedSpy(&popup, &SageDateRangePopup::rangeAccepted);
    popup.openRange(QDate(2023, 12, 5), QDate(), QDate(2026, 10, 7));
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    QTest::keyClick(&popup, Qt::Key_Return);
    QVERIFY(popup.isVisible());
    QCOMPARE(acceptedSpy.count(), 0);

    popup.openRange(QDate(2026, 9, 23), QDate(2026, 10, 6), QDate(2026, 10, 7));
    QTest::keyClick(&popup, Qt::Key_Return);
    QVERIFY(!popup.isVisible());
    QCOMPARE(acceptedSpy.count(), 1);
    QCOMPARE(acceptedSpy.at(0).at(0).toDate(), QDate(2026, 9, 23));
    QCOMPARE(acceptedSpy.at(0).at(1).toDate(), QDate(2026, 10, 6));
    QCOMPARE(canceledSpy.count(), 0);
}

void SageSalesPeriodBarTest::outsideClickCancelsPopup()
{
    QWidget host;
    SageDateRangePopup popup(&host);
    QSignalSpy canceledSpy(&popup, &SageDateRangePopup::canceled);
    popup.openRange(QDate(2026, 9, 23), QDate(2026, 10, 6), QDate(2026, 10, 7));
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    QTest::mouseClick(&popup, Qt::LeftButton, Qt::NoModifier, QPoint(-10, -10));
    QTRY_VERIFY(!popup.isVisible());
    QCOMPARE(canceledSpy.count(), 1);
}

void SageSalesPeriodBarTest::customPillOpensPopupWithPreviousRange()
{
    SagePeriodBarHost host(1440);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesPeriodBar& bar = host.m_bar;
    QVERIFY(!bar.periodField().isVisible());
    QCOMPARE(bar.caption(), QStringLiteral("09.07 ~ 10.06 (30일) · 비교: 08.08 ~ 09.06"));

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::Custom));

    QVERIFY(bar.dateRangePopup().isVisible());
    QCOMPARE(bar.pillBar().selectedIndex(), static_cast<int>(SAGE_SALES_PERIODS.indexOf(SageSalesPeriod::Custom)));
    QCOMPARE(bar.dateRangePopup().draftFirstDate(), QDate(2026, 9, 7));
    QCOMPARE(bar.dateRangePopup().draftLastDate(), QDate(2026, 10, 6));
    QCOMPARE(bar.dateRangePopup().calendar().rightMonth(), QDate(2026, 10, 1));
    QVERIFY(bar.periodField().isVisible());
    QCOMPARE(bar.periodField().text(), QStringLiteral("2026.09.07 ~ 2026.10.06"));
    QCOMPARE(bar.period(), SageSalesPeriod::RecentMonth);
    QCOMPARE(host.m_changes.size(), 0);
    bar.dateRangePopup().close();
}

void SageSalesPeriodBarTest::customPillAfterTodayPreselectsToday()
{
    SagePeriodBarHost host(1440);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesPeriodBar& bar = host.m_bar;

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::Today));
    QCOMPARE(bar.periodField().text(), QStringLiteral("00:00 ~ 현재 14:32"));
    QCOMPARE(bar.caption(), QStringLiteral("비교: 어제 00:00 ~ 14:32"));

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::Custom));
    QCOMPARE(bar.dateRangePopup().draftFirstDate(), QDate(2026, 10, 7));
    QCOMPARE(bar.dateRangePopup().draftLastDate(), QDate(2026, 10, 7));
    bar.dateRangePopup().close();
}

void SageSalesPeriodBarTest::cancelRestoresPreviousPillWithoutSignal()
{
    SagePeriodBarHost host(1440);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesPeriodBar& bar = host.m_bar;

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::Custom));
    clickDate(bar.dateRangePopup().calendar(), QDate(2026, 9, 20));
    QCOMPARE(bar.periodField().text(), QStringLiteral("2026.09.20 ~"));
    QTest::keyClick(&bar.dateRangePopup(), Qt::Key_Escape);

    QVERIFY(!bar.dateRangePopup().isVisible());
    QCOMPARE(bar.pillBar().selectedIndex(), static_cast<int>(SAGE_SALES_PERIODS.indexOf(SageSalesPeriod::RecentMonth)));
    QCOMPARE(bar.period(), SageSalesPeriod::RecentMonth);
    QVERIFY(!bar.periodField().isVisible());
    QVERIFY(!bar.periodField().isPopupOpen());
    QCOMPARE(host.m_changes.size(), 0);
}

void SageSalesPeriodBarTest::confirmEmitsCustomPeriod()
{
    SagePeriodBarHost host(1440);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesPeriodBar& bar = host.m_bar;

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::Custom));
    clickDate(bar.dateRangePopup().calendar(), QDate(2026, 9, 23));
    clickDate(bar.dateRangePopup().calendar(), QDate(2026, 10, 6));
    QTest::keyClick(&bar.dateRangePopup(), Qt::Key_Return);

    QCOMPARE(host.m_changes.size(), 1);
    QCOMPARE(host.m_changes.at(0).m_period, SageSalesPeriod::Custom);
    QCOMPARE(host.m_changes.at(0).m_range.firstDate(), QDate(2026, 9, 23));
    QCOMPARE(host.m_changes.at(0).m_range.lastDate(), QDate(2026, 10, 6));
    QCOMPARE(bar.periodField().text(), QStringLiteral("2026.09.23 ~ 2026.10.06"));
    QCOMPARE(bar.caption(), QStringLiteral("14일 · 비교: 2026.09.09 ~ 2026.09.22"));
    QVERIFY(!bar.periodField().isPopupOpen());

    QTest::mouseClick(&bar.periodField(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));
    QVERIFY(bar.dateRangePopup().isVisible());
    QCOMPARE(bar.dateRangePopup().draftFirstDate(), QDate(2026, 9, 23));
    QCOMPARE(bar.dateRangePopup().draftLastDate(), QDate(2026, 10, 6));
    bar.dateRangePopup().close();
    QCOMPARE(host.m_changes.size(), 1);
}

void SageSalesPeriodBarTest::otherPillEmitsImmediately()
{
    SagePeriodBarHost host(1440);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesPeriodBar& bar = host.m_bar;

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::RecentWeek));
    QCOMPARE(host.m_changes.size(), 1);
    QCOMPARE(host.m_changes.at(0).m_period, SageSalesPeriod::RecentWeek);
    QCOMPARE(host.m_changes.at(0).m_range.firstDate(), QDate(2026, 9, 30));
    QCOMPARE(host.m_changes.at(0).m_range.lastDate(), QDate(2026, 10, 6));
    QCOMPARE(bar.caption(), QStringLiteral("09.30 ~ 10.06 (7일) · 비교: 09.23 ~ 09.29"));
    QVERIFY(!bar.dateRangePopup().isVisible());

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::RecentWeek));
    QCOMPARE(host.m_changes.size(), 1);
}

void SageSalesPeriodBarTest::hourPopupListsHoursAndBlocksFuture()
{
    QWidget host;
    SageHourRangePopup popup(&host);
    popup.openRange(designNow(), QTime(0, 0), QTime(14, 32));

    QComboBox& startCombo = popup.startCombo();
    QCOMPARE(startCombo.count(), 24);
    QCOMPARE(startCombo.itemText(0), QStringLiteral("00:00"));
    QCOMPARE(startCombo.itemText(23), QStringLiteral("23:00"));
    QCOMPARE(startCombo.currentText(), QStringLiteral("00:00"));
    QVERIFY(startCombo.model()->flags(startCombo.model()->index(14, 0)).testFlag(Qt::ItemIsEnabled));
    QVERIFY(!startCombo.model()->flags(startCombo.model()->index(15, 0)).testFlag(Qt::ItemIsEnabled));

    QComboBox& endCombo = popup.endCombo();
    QCOMPARE(endCombo.itemText(0), QStringLiteral("01:00"));
    QCOMPARE(endCombo.itemText(13), QStringLiteral("14:00"));
    QCOMPARE(endCombo.itemText(14), QStringLiteral("현재 14:32"));
    QCOMPARE(endCombo.itemText(15), QStringLiteral("15:00"));
    QCOMPARE(endCombo.currentText(), QStringLiteral("현재 14:32"));
    QVERIFY(endCombo.model()->flags(endCombo.model()->index(14, 0)).testFlag(Qt::ItemIsEnabled));
    QVERIFY(!endCombo.model()->flags(endCombo.model()->index(15, 0)).testFlag(Qt::ItemIsEnabled));
    QCOMPARE(endCombo.maxVisibleItems(), 7);
    QVERIFY(findLabelText(popup, QStringLiteral("오늘")) == QStringLiteral("오늘 · 2026.10.07 (수)"));
}

void SageSalesPeriodBarTest::hourPopupListsEachTimeOnce_data()
{
    QTest::addColumn<QTime>("currentTime");
    QTest::addColumn<int>("endCount");
    QTest::addColumn<int>("currentIndex");
    QTest::addColumn<QString>("currentText");

    QTest::newRow("on the hour") << QTime(14, 0) << 23 << 13 << QStringLiteral("현재 14:00");
    QTest::newRow("midnight") << QTime(0, 0) << 24 << 0 << QStringLiteral("현재 00:00");
    QTest::newRow("past the hour") << QTime(14, 32) << 24 << 14 << QStringLiteral("현재 14:32");
}

void SageSalesPeriodBarTest::hourPopupListsEachTimeOnce()
{
    QFETCH(QTime, currentTime);
    QFETCH(int, endCount);
    QFETCH(int, currentIndex);
    QFETCH(QString, currentText);

    QWidget host;
    SageHourRangePopup popup(&host);
    popup.openRange(QDateTime(QDate(2026, 10, 7), currentTime), QTime(0, 0), currentTime);

    QComboBox& startCombo = popup.startCombo();
    QCOMPARE(startCombo.count(), 24);
    for (int index = 0; index < startCombo.count(); ++index) {
        QCOMPARE(startCombo.itemText(index), QTime(index, 0).toString(QStringLiteral("HH:mm")));
    }

    QComboBox& endCombo = popup.endCombo();
    QCOMPARE(endCombo.count(), endCount);
    QStringList endTexts;
    for (int index = 0; index < endCombo.count(); ++index) {
        endTexts.append(endCombo.itemText(index));
    }
    QCOMPARE(endTexts.filter(QStringLiteral("현재")), QStringList{currentText});
    QCOMPARE(endTexts.removeDuplicates(), 0);
    QCOMPARE(endCombo.itemText(currentIndex), currentText);
    QCOMPARE(endCombo.currentText(), currentText);
    QVERIFY(endCombo.model()->flags(endCombo.model()->index(currentIndex, 0)).testFlag(Qt::ItemIsEnabled));
    QVERIFY(!endCombo.model()->flags(endCombo.model()->index(currentIndex + 1, 0)).testFlag(Qt::ItemIsEnabled));
}

void SageSalesPeriodBarTest::hourPopupWidensToFitEndComboText()
{
    QWidget host;
    SageHourRangePopup popup(&host);
    popup.openRange(designNow(), QTime(0, 0), QTime(14, 32));
    popup.show();
    QVERIFY(QTest::qWaitForWindowExposed(&popup));

    QComboBox& startCombo = popup.startCombo();
    QComboBox& endCombo = popup.endCombo();
    const QFontMetrics metrics(endCombo.font());
    QVERIFY(endCombo.width() >= metrics.boundingRect(QStringLiteral("현재 14:32")).width() + (1 + 10) * 2 + 9);
    QVERIFY(endCombo.width() >= endCombo.sizeHint().width());
    QVERIFY(startCombo.width() >= startCombo.sizeHint().width());
    QVERIFY(popup.width() >= 320);
    const int rowWidth = labelLayoutWidth(popup, QStringLiteral("시작")) + layoutWidth(startCombo) +
                         labelLayoutWidth(popup, QStringLiteral("~")) +
                         labelLayoutWidth(popup, QStringLiteral("종료")) + layoutWidth(endCombo) + 8 * 4;
    QCOMPARE(popup.width(), qMax(320, 1 * 2 + 16 * 2 + rowWidth));
    popup.close();
}

void SageSalesPeriodBarTest::hourPopupConfirmEmitsToday()
{
    SagePeriodBarHost host(1440);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesPeriodBar& bar = host.m_bar;
    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::Today));
    QCOMPARE(host.m_changes.size(), 1);

    QTest::mouseClick(&bar.periodField(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));
    SageHourRangePopup& popup = bar.hourRangePopup();
    QVERIFY(popup.isVisible());
    QVERIFY(bar.periodField().isPopupOpen());
    popup.startCombo().setCurrentIndex(9);
    popup.endCombo().setCurrentIndex(12);
    QTest::keyClick(&popup, Qt::Key_Return);

    QVERIFY(!popup.isVisible());
    QCOMPARE(host.m_changes.size(), 2);
    QCOMPARE(host.m_changes.at(1).m_period, SageSalesPeriod::Today);
    QCOMPARE(host.m_changes.at(1).m_range.startTime(), QTime(9, 0));
    QCOMPARE(host.m_changes.at(1).m_range.endTime(), QTime(13, 0));
    QVERIFY(!bar.periodField().isPopupOpen());
}

void SageSalesPeriodBarTest::popupOpensBelowFieldLeft()
{
    SagePeriodBarHost host(1440);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesPeriodBar& bar = host.m_bar;

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::Custom));
    const SagePeriodField& field = bar.periodField();
    QCOMPARE(field.x(), bar.pillBar().width() + 12);
    QCOMPARE(field.height(), 32);
    QCOMPARE(bar.dateRangePopup().width(), 560);
    QCOMPARE(bar.dateRangePopup().pos(), field.mapToGlobal(QPoint(0, 36)));
    bar.dateRangePopup().close();
}

void SageSalesPeriodBarTest::popupAlignsToFieldRightWhenWindowIsNarrow()
{
    SagePeriodBarHost host(640);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesPeriodBar& bar = host.m_bar;

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::Custom));
    const SagePeriodField& field = bar.periodField();
    const QPoint fieldRight = field.mapToGlobal(QPoint(field.width(), 36));
    QCOMPARE(bar.dateRangePopup().pos(), QPoint(fieldRight.x() - 560, fieldRight.y()));
    bar.dateRangePopup().close();
}

void SageSalesPeriodBarTest::hourPopupAlignsToFieldRightWithFittedWidth()
{
    int fieldLeft = 0;
    int popupWidth = 0;
    {
        SagePeriodBarHost probe(1440);
        probe.show();
        QVERIFY(QTest::qWaitForWindowExposed(&probe));
        SageSalesPeriodBar& probeBar = probe.m_bar;
        QTest::mouseClick(&probeBar.pillBar(), Qt::LeftButton, Qt::NoModifier,
                          pillCenter(probeBar, SageSalesPeriod::Today));
        QTest::mouseClick(&probeBar.periodField(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));
        fieldLeft = probeBar.periodField().mapTo(&probe, QPoint(0, 0)).x();
        popupWidth = probeBar.hourRangePopup().width();
        probeBar.hourRangePopup().close();
    }

    SagePeriodBarHost host(fieldLeft + popupWidth - 1);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesPeriodBar& bar = host.m_bar;

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::Today));
    QTest::mouseClick(&bar.periodField(), Qt::LeftButton, Qt::NoModifier, QPoint(10, 16));
    SageHourRangePopup& popup = bar.hourRangePopup();
    QVERIFY(popup.isVisible());
    QVERIFY(popup.width() > 320);
    const SagePeriodField& field = bar.periodField();
    QVERIFY(field.mapToGlobal(QPoint(0, 0)).x() + popup.width() > host.mapToGlobal(QPoint(host.width(), 0)).x());
    const QPoint fieldRight = field.mapToGlobal(QPoint(field.width(), 36));
    QCOMPARE(popup.pos(), QPoint(fieldRight.x() - popup.width(), fieldRight.y()));
    popup.close();
}

void SageSalesPeriodBarTest::openFieldDrawsPrimaryBorder()
{
    SagePeriodBarHost host(1440);
    host.show();
    QVERIFY(QTest::qWaitForWindowExposed(&host));
    SageSalesPeriodBar& bar = host.m_bar;

    QTest::mouseClick(&bar.pillBar(), Qt::LeftButton, Qt::NoModifier, pillCenter(bar, SageSalesPeriod::Custom));
    QCOMPARE(bar.periodField().grab().toImage().pixelColor(0, 10), QColor(154, 107, 63));
    bar.dateRangePopup().close();
    QCOMPARE(bar.periodField().grab().toImage().pixelColor(0, 10), QColor(220, 214, 205));
}

QTEST_MAIN(SageSalesPeriodBarTest)

#include "SageSalesPeriodBarTest.moc"
