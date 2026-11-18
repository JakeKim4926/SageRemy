#include "core/dashboard/SageSalesPeriodRange.h"

#include "core/dashboard/SageDashboardDefine.h"

#include <QDate>
#include <QObject>
#include <QTest>
#include <QTime>

#include <optional>

class SageSalesPeriodRangeTest : public QObject
{
    Q_OBJECT

private slots:
    void recentWeekEndsYesterday();
    void recentMonthComparesWithPreviousThirtyDays();
    void customDaysComparesWithSameLengthBefore();
    void todayComparesWithYesterdaySameHours();
    void todayHoursEndOnTheHour();
    void emptyOnlyWhenStartReachesEnd();
    void customLimitIsOneYearMinusOneDay();
    void customLimitIncludesLeapDay();
    void customLimitFromLeapDay();
    void customFirstDateLimitIsOneYearBack();
    void customEarliestDateIsJanuaryFirstTenYearsBack();
    void customRangeRejectsFutureAndReversedDates();
    void customRangeAllowsUpToLimit();
    void customRangeRejectsStartBeforeEarliestDate();
    void visitorComparisonScopeFollowsCurrentHour();
    void visitorComparisonNamesCompletedHourTimes();
};

void SageSalesPeriodRangeTest::recentWeekEndsYesterday()
{
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromRecentDays(SAGE_RECENT_WEEK_DAYS, QDate(2026, 10, 7));

    QCOMPARE(range.binUnit(), SageSalesBinUnit::Day);
    QCOMPARE(range.firstDate(), QDate(2026, 9, 30));
    QCOMPARE(range.lastDate(), QDate(2026, 10, 6));
    QCOMPARE(range.previousFirstDate(), QDate(2026, 9, 23));
    QCOMPARE(range.previousLastDate(), QDate(2026, 9, 29));
    QCOMPARE(range.dayCount(), 7);
}

void SageSalesPeriodRangeTest::recentMonthComparesWithPreviousThirtyDays()
{
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromRecentDays(SAGE_RECENT_MONTH_DAYS, QDate(2026, 10, 7));

    QCOMPARE(range.firstDate(), QDate(2026, 9, 7));
    QCOMPARE(range.lastDate(), QDate(2026, 10, 6));
    QCOMPARE(range.previousFirstDate(), QDate(2026, 8, 8));
    QCOMPARE(range.previousLastDate(), QDate(2026, 9, 6));
    QCOMPARE(range.dayCount(), 30);
}

void SageSalesPeriodRangeTest::customDaysComparesWithSameLengthBefore()
{
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 23), QDate(2026, 10, 6));

    QCOMPARE(range.dayCount(), 14);
    QCOMPARE(range.previousFirstDate(), QDate(2026, 9, 9));
    QCOMPARE(range.previousLastDate(), QDate(2026, 9, 22));
}

void SageSalesPeriodRangeTest::todayComparesWithYesterdaySameHours()
{
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(14, 32));

    QCOMPARE(range.binUnit(), SageSalesBinUnit::Hour);
    QCOMPARE(range.firstDate(), QDate(2026, 10, 7));
    QCOMPARE(range.lastDate(), QDate(2026, 10, 7));
    QCOMPARE(range.previousFirstDate(), QDate(2026, 10, 6));
    QCOMPARE(range.previousLastDate(), QDate(2026, 10, 6));
    QCOMPARE(range.startTime(), QTime(0, 0));
    QCOMPARE(range.endTime(), QTime(14, 32));
    QVERIFY(range.isEndCurrentTime());
}

void SageSalesPeriodRangeTest::todayHoursEndOnTheHour()
{
    const SageSalesPeriodRange range =
        SageSalesPeriodRange::fromTodayHours(QDate(2026, 10, 7), QTime(9, 0), QTime(13, 0));

    QCOMPARE(range.binUnit(), SageSalesBinUnit::Hour);
    QCOMPARE(range.firstDate(), QDate(2026, 10, 7));
    QCOMPARE(range.previousFirstDate(), QDate(2026, 10, 6));
    QCOMPARE(range.startTime(), QTime(9, 0));
    QCOMPARE(range.endTime(), QTime(13, 0));
    QVERIFY(!range.isEndCurrentTime());
    QVERIFY(!SageSalesPeriodRange::fromRecentDays(7, QDate(2026, 10, 7)).isEndCurrentTime());
}

void SageSalesPeriodRangeTest::emptyOnlyWhenStartReachesEnd()
{
    const QDate referenceDate(2026, 10, 7);
    QVERIFY(SageSalesPeriodRange::fromToday(referenceDate, QTime(0, 0), QTime(0, 0)).isEmpty());
    QVERIFY(SageSalesPeriodRange::fromToday(referenceDate, QTime(14, 0), QTime(14, 0)).isEmpty());
    QVERIFY(!SageSalesPeriodRange::fromToday(referenceDate, QTime(0, 0), QTime(0, 1)).isEmpty());
    QVERIFY(!SageSalesPeriodRange::fromToday(referenceDate, QTime(14, 0), QTime(14, 32)).isEmpty());
    QVERIFY(!SageSalesPeriodRange::fromTodayHours(referenceDate, QTime(9, 0), QTime(13, 0)).isEmpty());
    QVERIFY(!SageSalesPeriodRange::fromRecentDays(7, referenceDate).isEmpty());
    QVERIFY(!SageSalesPeriodRange::fromCustomDays(QDate(2026, 10, 6), QDate(2026, 10, 6)).isEmpty());
}

void SageSalesPeriodRangeTest::customLimitIsOneYearMinusOneDay()
{
    QCOMPARE(SageSalesPeriodRange::customLastDateLimit(QDate(2025, 3, 1)), QDate(2026, 2, 28));
    QCOMPARE(QDate(2025, 3, 1).daysTo(QDate(2026, 2, 28)), static_cast<qint64>(364));
    QCOMPARE(SageSalesPeriodRange::customLastDateLimit(QDate(2026, 1, 1)), QDate(2026, 12, 31));
}

void SageSalesPeriodRangeTest::customLimitIncludesLeapDay()
{
    QCOMPARE(SageSalesPeriodRange::customLastDateLimit(QDate(2023, 12, 5)), QDate(2024, 12, 4));
    QCOMPARE(QDate(2023, 12, 5).daysTo(QDate(2024, 12, 4)), static_cast<qint64>(365));
}

void SageSalesPeriodRangeTest::customLimitFromLeapDay()
{
    QCOMPARE(SageSalesPeriodRange::customLastDateLimit(QDate(2024, 2, 29)), QDate(2025, 2, 28));
    QCOMPARE(SageSalesPeriodRange::customFirstDateLimit(QDate(2024, 2, 29)), QDate(2023, 3, 2));
}

void SageSalesPeriodRangeTest::customFirstDateLimitIsOneYearBack()
{
    QCOMPARE(SageSalesPeriodRange::customFirstDateLimit(QDate(2023, 12, 5)), QDate(2022, 12, 6));
    QCOMPARE(SageSalesPeriodRange::customFirstDateLimit(QDate(2026, 3, 31)), QDate(2025, 4, 1));
}

void SageSalesPeriodRangeTest::customEarliestDateIsJanuaryFirstTenYearsBack()
{
    QCOMPARE(SageSalesPeriodRange::customEarliestDate(QDate(2026, 11, 10)), QDate(2016, 1, 1));
    QCOMPARE(SageSalesPeriodRange::customEarliestDate(QDate(2026, 1, 1)), QDate(2016, 1, 1));
    QCOMPARE(SageSalesPeriodRange::customEarliestDate(QDate(2027, 12, 31)), QDate(2017, 1, 1));
}

void SageSalesPeriodRangeTest::customRangeRejectsFutureAndReversedDates()
{
    const QDate referenceDate(2026, 10, 7);

    QCOMPARE(SageSalesPeriodRange::isCustomRangeAllowed(QDate(2026, 10, 1), QDate(2026, 10, 8), referenceDate), false);
    QCOMPARE(SageSalesPeriodRange::isCustomRangeAllowed(QDate(2026, 10, 6), QDate(2026, 10, 1), referenceDate), false);
    QCOMPARE(SageSalesPeriodRange::isCustomRangeAllowed(QDate(2025, 10, 6), QDate(2026, 10, 6), referenceDate), false);
}

void SageSalesPeriodRangeTest::customRangeAllowsUpToLimit()
{
    const QDate referenceDate(2026, 10, 7);

    QCOMPARE(SageSalesPeriodRange::isCustomRangeAllowed(QDate(2025, 10, 8), QDate(2026, 10, 7), referenceDate), true);
    QCOMPARE(SageSalesPeriodRange::isCustomRangeAllowed(QDate(2026, 10, 7), QDate(2026, 10, 7), referenceDate), true);
    QCOMPARE(SageSalesPeriodRange::isCustomRangeAllowed(QDate(2023, 12, 5), QDate(2024, 12, 4), referenceDate), true);
}

void SageSalesPeriodRangeTest::customRangeRejectsStartBeforeEarliestDate()
{
    const QDate referenceDate(2026, 10, 7);

    QCOMPARE(SageSalesPeriodRange::isCustomRangeAllowed(QDate(2015, 12, 31), QDate(2016, 6, 30), referenceDate), false);
    QCOMPARE(SageSalesPeriodRange::isCustomRangeAllowed(QDate(2016, 1, 1), QDate(2016, 12, 31), referenceDate), true);
}

void SageSalesPeriodRangeTest::visitorComparisonScopeFollowsCurrentHour()
{
    const QDate today(2026, 10, 7);
    QCOMPARE(SageSalesPeriodRange::fromToday(today, QTime(0, 0), QTime(14, 32)).visitorComparisonScope(),
             SageSalesComparisonScope::CompletedHours);
    QCOMPARE(SageSalesPeriodRange::fromToday(today, QTime(9, 0), QTime(14, 32)).visitorComparisonScope(),
             SageSalesComparisonScope::CompletedHours);
    QCOMPARE(SageSalesPeriodRange::fromToday(today, QTime(0, 0), QTime(14, 0)).visitorComparisonScope(),
             SageSalesComparisonScope::WholeRange);
    QCOMPARE(SageSalesPeriodRange::fromToday(today, QTime(0, 0), QTime(0, 30)).visitorComparisonScope(),
             SageSalesComparisonScope::NoCompletedHour);
    QCOMPARE(SageSalesPeriodRange::fromToday(today, QTime(9, 0), QTime(9, 30)).visitorComparisonScope(),
             SageSalesComparisonScope::NoCompletedHour);
    QCOMPARE(SageSalesPeriodRange::fromToday(today, QTime(23, 0), QTime(23, 30)).visitorComparisonScope(),
             SageSalesComparisonScope::NoCompletedHour);
    QCOMPARE(SageSalesPeriodRange::fromToday(today, QTime(14, 0), QTime(14, 0)).visitorComparisonScope(),
             SageSalesComparisonScope::WholeRange);
    QCOMPARE(SageSalesPeriodRange::fromTodayHours(today, QTime(9, 0), QTime(13, 0)).visitorComparisonScope(),
             SageSalesComparisonScope::WholeRange);
    QCOMPARE(SageSalesPeriodRange::fromRecentDays(SAGE_RECENT_WEEK_DAYS, today).visitorComparisonScope(),
             SageSalesComparisonScope::WholeRange);
}

void SageSalesPeriodRangeTest::visitorComparisonNamesCompletedHourTimes()
{
    const SageSalesPeriodRange range = SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(9, 0), QTime(14, 32));

    QCOMPARE(range.completedHourCount(), 5);
    QCOMPARE(range.completedHoursEndTime(), QTime(14, 0));
    const std::optional<QTime> firstHourEndTime = range.firstHourEndTime();
    QVERIFY(firstHourEndTime.has_value());
    QCOMPARE(*firstHourEndTime, QTime(10, 0));
    QVERIFY(!SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(23, 0), QTime(23, 30))
                 .firstHourEndTime()
                 .has_value());
}

QTEST_GUILESS_MAIN(SageSalesPeriodRangeTest)

#include "SageSalesPeriodRangeTest.moc"
