#include "ui/widgets/SageMallSalesTableDelegate.h"

#include "SageTestDashboardSales.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/models/SageMallSalesTableModel.h"

#include <QChar>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFont>
#include <QFontMetrics>
#include <QModelIndex>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QTime>

using SageTestDashboardSales::allStatuses;

namespace {

QModelIndex messageIndex(const SageMallSalesTableModel& model)
{
    return model.index(0, static_cast<int>(SageMallSalesColumn::Value));
}

QString detailOf(const QModelIndex& index)
{
    return index.data(static_cast<int>(SageMallSalesRole::Detail)).toString();
}

}

class SageMallSalesTableDelegateTest : public QObject
{
    Q_OBJECT

private slots:
    void unlinkedDetailElidesPathInMiddle();
    void errorDetailElidesAtEnd();
    void rocketGrowthDetailPicksFirstFormThatFits();
};

void SageMallSalesTableDelegateTest::unlinkedDetailElidesPathInMiddle()
{
    const QString folders = QStringList(20, QStringLiteral("folder")).join(QLatin1Char('/'));
    const QString filePath = QStringLiteral("C:/Sage/%1/sageremy.ini").arg(folders);
    SageMallSalesTableModel model;
    model.setSettingsFilePath(filePath);
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}),
                  allStatuses(SageMallSalesState::Unlinked));
    const QModelIndex index = messageIndex(model);
    const QString detail = detailOf(index);
    const QFont font;
    const QFontMetrics metrics(font);
    const int width = metrics.horizontalAdvance(detail) * 3 / 4;

    const QString elided = SageMallSalesTableDelegate::elidedDetail(index, font, width);

    QVERIFY(elided.contains(QChar(0x2026)));
    QVERIFY(!elided.endsWith(QChar(0x2026)));
    QVERIFY(elided.startsWith(QDir::toNativeSeparators(QStringLiteral("C:/Sage/"))));
    QVERIFY(elided.endsWith(detail.mid(detail.indexOf(QStringLiteral("sageremy.ini")))));
    QVERIFY(metrics.horizontalAdvance(elided) <= width);
}

void SageMallSalesTableDelegateTest::errorDetailElidesAtEnd()
{
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}),
                  allStatuses(SageMallSalesState::Error, QStringLiteral("네트워크 연결 실패")));
    const QModelIndex index = messageIndex(model);
    const QString detail = detailOf(index);
    const QFont font;
    const int width = QFontMetrics(font).horizontalAdvance(detail) / 2;

    const QString elided = SageMallSalesTableDelegate::elidedDetail(index, font, width);

    QVERIFY(elided.endsWith(QChar(0x2026)));
    QVERIFY(detail.startsWith(elided.chopped(1)));
}

void SageMallSalesTableDelegateTest::rocketGrowthDetailPicksFirstFormThatFits()
{
    QList<SageMallSalesStatusDto> statuses =
        allStatuses(SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    statuses[1].m_errorKind = SageMallErrorKind::RocketGrowth;
    statuses[1].m_lastSuccess = QDateTime(QDate(2026, 11, 16), QTime(9, 5));
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}), statuses);
    const QModelIndex index = model.index(1, static_cast<int>(SageMallSalesColumn::Value));
    const QStringList forms = index.data(static_cast<int>(SageMallSalesRole::DetailForms)).toStringList();
    const QFont font;
    const QFontMetrics metrics(font);
    QCOMPARE(forms.size(), 2);

    QCOMPARE(SageMallSalesTableDelegate::elidedDetail(index, font, metrics.horizontalAdvance(forms.at(0))),
             forms.at(0));
    QCOMPARE(SageMallSalesTableDelegate::elidedDetail(index, font, metrics.horizontalAdvance(forms.at(0)) - 1),
             forms.at(1));
    const int narrowWidth = metrics.horizontalAdvance(forms.at(1)) - 1;
    const QString elided = SageMallSalesTableDelegate::elidedDetail(index, font, narrowWidth);
    QVERIFY(elided.endsWith(QChar(0x2026)));
    QVERIFY(forms.at(1).startsWith(elided.chopped(1)));
    QVERIFY(metrics.horizontalAdvance(elided) <= narrowWidth);
}

QTEST_MAIN(SageMallSalesTableDelegateTest)
#include "SageMallSalesTableDelegateTest.moc"
