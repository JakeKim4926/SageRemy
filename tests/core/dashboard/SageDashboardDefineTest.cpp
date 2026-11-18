#include "core/dashboard/SageDashboardDefine.h"

#include "SageTestTimeZone.h"

#include <QByteArray>
#include <QDateTime>
#include <QObject>
#include <QString>
#include <QTest>

class SageDashboardDefineTest : public QObject
{
    Q_OBJECT

private slots:
    void mallSectionNameMatchesIniSection();
    void currentKstDateTimeIgnoresProcessTimeZone_data();
    void currentKstDateTimeIgnoresProcessTimeZone();
};

void SageDashboardDefineTest::mallSectionNameMatchesIniSection()
{
    QCOMPARE(mallSectionName(SageMall::Naver), QStringLiteral("naver"));
    QCOMPARE(mallSectionName(SageMall::Coupang), QStringLiteral("coupang"));
    QCOMPARE(mallSectionName(SageMall::Cafe24), QStringLiteral("cafe24"));
    QCOMPARE(mallSectionName(SageMall::Kurly), QStringLiteral("kurly"));
}

void SageDashboardDefineTest::currentKstDateTimeIgnoresProcessTimeZone_data()
{
    SageTestTimeZone::addNonKstTimeZoneRows();
}

void SageDashboardDefineTest::currentKstDateTimeIgnoresProcessTimeZone()
{
    QFETCH(QByteArray, timeZone);
    QFETCH(int, januaryOffsetSeconds);
    const SageTestTimeZone::SageTestTimeZoneScope timeZoneScope(timeZone);
    QCOMPARE(SageTestTimeZone::localJanuaryOffsetSeconds(), januaryOffsetSeconds);

    const QDateTime utcBefore = QDateTime::currentDateTimeUtc();
    const QDateTime now = currentKstDateTime();
    const QDateTime utcAfter = QDateTime::currentDateTimeUtc();

    QCOMPARE(now.offsetFromUtc(), 32400);
    QVERIFY(now >= utcBefore);
    QVERIFY(now <= utcAfter);
    QCOMPARE(now.date(), utcAfter.addSecs(32400).date());
}

QTEST_GUILESS_MAIN(SageDashboardDefineTest)

#include "SageDashboardDefineTest.moc"
