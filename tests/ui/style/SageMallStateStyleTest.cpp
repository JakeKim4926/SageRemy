#include "ui/style/SageMallStateStyle.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "ui/widgets/SageBadge.h"

#include <QObject>
#include <QTest>

class SageMallStateStyleTest : public QObject
{
    Q_OBJECT

private slots:
    void mallStateMapsToBadgeVariant();
};

void SageMallStateStyleTest::mallStateMapsToBadgeVariant()
{
    QCOMPARE(SageMallStateStyle::badgeVariant(SageMallSalesState::Normal), SageBadge::SageBadgeVariant::Neutral);
    QCOMPARE(SageMallStateStyle::badgeVariant(SageMallSalesState::Loading), SageBadge::SageBadgeVariant::Loading);
    QCOMPARE(SageMallStateStyle::badgeVariant(SageMallSalesState::Refreshing), SageBadge::SageBadgeVariant::Loading);
    QCOMPARE(SageMallStateStyle::badgeVariant(SageMallSalesState::Error), SageBadge::SageBadgeVariant::Error);
    QCOMPARE(SageMallStateStyle::badgeVariant(SageMallSalesState::Unlinked), SageBadge::SageBadgeVariant::Unlinked);
    QCOMPARE(SageMallStateStyle::badgeVariant(SageMallSalesState::NotProvided),
             SageBadge::SageBadgeVariant::NotProvided);
    QCOMPARE(SageMallStateStyle::badgeVariant(SageMallSalesState::EmptyRange), SageBadge::SageBadgeVariant::EmptyRange);
}

QTEST_MAIN(SageMallStateStyleTest)

#include "SageMallStateStyleTest.moc"
