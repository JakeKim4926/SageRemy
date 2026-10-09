#include "core/dashboard/SageDashboardDefine.h"

#include <QObject>
#include <QString>
#include <QTest>

class SageDashboardDefineTest : public QObject
{
    Q_OBJECT

private slots:
    void mallSectionNameMatchesIniSection();
};

void SageDashboardDefineTest::mallSectionNameMatchesIniSection()
{
    QCOMPARE(mallSectionName(SageMall::Naver), QStringLiteral("naver"));
    QCOMPARE(mallSectionName(SageMall::Coupang), QStringLiteral("coupang"));
    QCOMPARE(mallSectionName(SageMall::Cafe24), QStringLiteral("cafe24"));
    QCOMPARE(mallSectionName(SageMall::Kurly), QStringLiteral("kurly"));
}

QTEST_GUILESS_MAIN(SageDashboardDefineTest)

#include "SageDashboardDefineTest.moc"
