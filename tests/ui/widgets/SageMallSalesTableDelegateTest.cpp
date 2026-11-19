#include "ui/widgets/SageMallSalesTableDelegate.h"

#include "SageTestDashboardSales.h"
#include "SageTestToolTip.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/models/SageMallSalesTableModel.h"
#include "ui/style/SageFontCatalog.h"
#include "ui/style/SageFontRegistry.h"

#include <QChar>
#include <QColor>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFont>
#include <QFontMetrics>
#include <QImage>
#include <QList>
#include <QModelIndex>
#include <QObject>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QTableView>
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

QRect redInkBounds(const QImage& image, const QRect& area)
{
    QRect bounds;
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            const QColor color = image.pixelColor(x, y);
            if (color.red() - color.green() > 30) {
                bounds |= QRect(x, y, 1, 1);
            }
        }
    }
    return bounds;
}

}

class SageMallSalesTableDelegateTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void unlinkedDetailElidesPathInMiddle();
    void errorDetailElidesAtEnd();
    void rocketGrowthDetailPicksFirstFormThatFits();
    void connectionErrorDetailDropsRetryHintWhenNarrow();
    void causeElidesAtCauseMaxWidth();
    void shortCauseKeepsItsOwnWidth();
    void longCauseBesideDetailButtonLeavesRocketGrowthReasonOnly();
    void longCauseInkStaysWithinCauseMaxWidth();
    void causeToolTipShowsShortCauseOnlyWhenCauseIsCut();
    void notComparedDeltaIsMutedGray();
};

void SageMallSalesTableDelegateTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
}

void SageMallSalesTableDelegateTest::unlinkedDetailElidesPathInMiddle()
{
    const QString folders = QStringList(20, QStringLiteral("folder")).join(QLatin1Char('/'));
    const QString filePath = QStringLiteral("C:/Sage/%1/sageremy.ini").arg(folders);
    SageMallSalesTableModel model;
    model.setSettingsFilePath(filePath);
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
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
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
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
    statuses[1].m_lastSuccess = QDateTime(QDate(2026, 11, 16), QTime(9, 5), kstTimeZone());
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()), statuses);
    const QModelIndex index = model.index(1, static_cast<int>(SageMallSalesColumn::Value));
    const QStringList forms = index.data(static_cast<int>(SageMallSalesRole::DetailForms)).toStringList();
    const QFont font;
    const QFontMetrics metrics(font);
    QCOMPARE(forms.size(), 3);
    QCOMPARE(forms.at(2), QStringLiteral("로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다"));

    QCOMPARE(SageMallSalesTableDelegate::elidedDetail(index, font, metrics.horizontalAdvance(forms.at(0))),
             forms.at(0));
    QCOMPARE(SageMallSalesTableDelegate::elidedDetail(index, font, metrics.horizontalAdvance(forms.at(0)) - 1),
             forms.at(1));
    QCOMPARE(SageMallSalesTableDelegate::elidedDetail(index, font, metrics.horizontalAdvance(forms.at(1)) - 1),
             forms.at(2));
    const int narrowWidth = metrics.horizontalAdvance(forms.at(2)) - 1;
    const QString elided = SageMallSalesTableDelegate::elidedDetail(index, font, narrowWidth);
    QVERIFY(elided.endsWith(QChar(0x2026)));
    QVERIFY(forms.at(2).startsWith(elided.chopped(1)));
    QVERIFY(metrics.horizontalAdvance(elided) <= narrowWidth);
}

void SageMallSalesTableDelegateTest::connectionErrorDetailDropsRetryHintWhenNarrow()
{
    QList<SageMallSalesStatusDto> statuses =
        allStatuses(SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    statuses[0].m_lastSuccess = QDateTime(QDate(2026, 10, 6), QTime(23, 10), kstTimeZone());
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()), statuses);
    const QModelIndex index = messageIndex(model);
    const QStringList forms = index.data(static_cast<int>(SageMallSalesRole::DetailForms)).toStringList();
    const QFont font = SageFontCatalog::font(SageFontRole::Caption);
    const QFontMetrics metrics(font);
    QCOMPARE(forms, QStringList({QStringLiteral("마지막 성공 10.06 23:10 · 새로고침하면 다시 요청합니다"),
                                 QStringLiteral("마지막 성공 10.06 23:10")}));

    QCOMPARE(SageMallSalesTableDelegate::elidedDetail(index, font, 282), forms.at(0));
    QCOMPARE(SageMallSalesTableDelegate::elidedDetail(index, font, metrics.horizontalAdvance(forms.at(0)) - 1),
             forms.at(1));
}

void SageMallSalesTableDelegateTest::causeElidesAtCauseMaxWidth()
{
    const QString longCause = QStringLiteral("키 또는 인증 정보가 올바르지 않습니다. · 요청: 로켓그로스 "
                                             "paidDateFrom=20261020 paidDateTo=20261021 · 1쪽");
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::Error, longCause));
    const QModelIndex index = messageIndex(model);
    const QFont causeFont = SageFontCatalog::font(SageFontRole::CaptionStrong);
    const QFontMetrics metrics(causeFont);
    QVERIFY(metrics.horizontalAdvance(longCause) > 160);

    const QString elided = SageMallSalesTableDelegate::elidedCause(index, causeFont, 538);

    QVERIFY(elided.endsWith(QChar(0x2026)));
    QVERIFY(longCause.startsWith(elided.chopped(1)));
    QVERIFY(metrics.horizontalAdvance(elided) <= 160);
}

void SageMallSalesTableDelegateTest::shortCauseKeepsItsOwnWidth()
{
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)")));
    const QModelIndex index = messageIndex(model);
    const QFont causeFont = SageFontCatalog::font(SageFontRole::CaptionStrong);

    QCOMPARE(SageMallSalesTableDelegate::elidedCause(index, causeFont, 538), QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(SageMallSalesTableDelegate::elidedCause(index, causeFont, 40),
             QFontMetrics(causeFont).elidedText(QStringLiteral("인증 만료 (HTTP 401)"), Qt::ElideRight, 40));
}

void SageMallSalesTableDelegateTest::longCauseBesideDetailButtonLeavesRocketGrowthReasonOnly()
{
    QList<SageMallSalesStatusDto> statuses =
        allStatuses(SageMallSalesState::Error,
                    QStringLiteral("키 또는 인증 정보가 올바르지 않습니다. · 요청: 로켓그로스 paidDateFrom=20261020 "
                                   "paidDateTo=20261021 · 1쪽"));
    statuses[1].m_errorKind = SageMallErrorKind::RocketGrowth;
    statuses[1].m_lastSuccess = QDateTime(QDate(2026, 11, 16), QTime(9, 5), kstTimeZone());
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()), statuses);
    const QModelIndex index = model.index(1, static_cast<int>(SageMallSalesColumn::Value));
    const QStringList forms = index.data(static_cast<int>(SageMallSalesRole::DetailForms)).toStringList();
    QCOMPARE(forms.size(), 3);
    const QFont causeFont = SageFontCatalog::font(SageFontRole::CaptionStrong);
    const QFont detailFont = SageFontCatalog::font(SageFontRole::Caption);
    const int messageAreaWidth = 550 - 12 - 8 - 80;

    const int causeWidth = QFontMetrics(causeFont).horizontalAdvance(
        SageMallSalesTableDelegate::elidedCause(index, causeFont, messageAreaWidth));
    const int detailWidth = messageAreaWidth - causeWidth - 8;
    qInfo() << "cause" << causeWidth << "detail" << detailWidth << "form 1"
            << QFontMetrics(detailFont).horizontalAdvance(forms.at(0)) << "form 2"
            << QFontMetrics(detailFont).horizontalAdvance(forms.at(1)) << "form 3"
            << QFontMetrics(detailFont).horizontalAdvance(forms.at(2));

    QVERIFY(detailWidth >= 282);
    QCOMPARE(SageMallSalesTableDelegate::elidedDetail(index, detailFont, detailWidth), forms.at(2));
}

void SageMallSalesTableDelegateTest::longCauseInkStaysWithinCauseMaxWidth()
{
    const QString longCause = QStringLiteral("키 또는 인증 정보가 올바르지 않습니다. · 요청: 로켓그로스 "
                                             "paidDateFrom=20261020 paidDateTo=20261021 · 1쪽");
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::Error, longCause));
    QTableView tableView;
    SageMallSalesTableDelegate* delegate = new SageMallSalesTableDelegate(&tableView);
    tableView.setModel(&model);
    tableView.setItemDelegate(delegate);
    tableView.setColumnWidth(static_cast<int>(SageMallSalesColumn::Value), 600);
    tableView.resize(1200, 300);
    tableView.show();
    QVERIFY(QTest::qWaitForWindowExposed(&tableView));
    const QRect cellRect = tableView.visualRect(messageIndex(model));
    const QRect messageTextArea = cellRect.adjusted(0, 0, -(6 + 80 + 8), 0);

    const QRect causeInk = redInkBounds(tableView.viewport()->grab().toImage(), messageTextArea);

    QVERIFY(causeInk.isValid());
    QVERIFY(causeInk.left() >= cellRect.left() + 6);
    QVERIFY(causeInk.width() > 120);
    QVERIFY(causeInk.right() < cellRect.left() + 6 + 160);
}

void SageMallSalesTableDelegateTest::causeToolTipShowsShortCauseOnlyWhenCauseIsCut()
{
    const QRect cellRect(0, 0, 550, 34);
    QList<SageMallSalesStatusDto> fittingStatuses =
        allStatuses(SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)"));
    fittingStatuses[0].m_errorServerResponse = QStringLiteral("{\"code\": 401}");
    SageMallSalesTableModel fittingModel;
    fittingModel.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                         fittingStatuses);

    QVERIFY(SageMallSalesTableDelegate::causeToolTip(messageIndex(fittingModel), cellRect).isEmpty());

    const QString longCause = QStringLiteral("연동 정보를 저장하지 못했습니다. · 사유: 설정 파일 저장 실패.");
    QList<SageMallSalesStatusDto> longStatuses = allStatuses(SageMallSalesState::Error, longCause);
    longStatuses[0].m_errorDetail = QStringLiteral("File=/settings/sageremy.ini");
    longStatuses[0].m_errorServerResponse = QStringLiteral("{\"code\": 401}");
    SageMallSalesTableModel longModel;
    longModel.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                      longStatuses);
    const QString toolTip = SageMallSalesTableDelegate::causeToolTip(messageIndex(longModel), cellRect);

    QVERIFY(QFontMetrics(SageFontCatalog::font(SageFontRole::CaptionStrong)).horizontalAdvance(longCause) > 160);
    QCOMPARE(SageTestToolTip::shownText(toolTip), longCause);
}

void SageMallSalesTableDelegateTest::notComparedDeltaIsMutedGray()
{
    SageMallSalesTableModel model;
    model.setData(SageSalesSummary(SageSalesMetric::Visitors, SageSalesBasis{},
                                   SageTestDashboardSales::designTodaySales(0, 30),
                                   SageSalesPeriodRange::fromToday(QDate(2026, 10, 7), QTime(0, 0), QTime(0, 30))),
                  allStatuses(SageMallSalesState::Normal));

    QCOMPARE(SageMallSalesTableDelegate::deltaColor(model.index(0, static_cast<int>(SageMallSalesColumn::Delta))),
             QColor(122, 112, 100));
}

QTEST_MAIN(SageMallSalesTableDelegateTest)
#include "SageMallSalesTableDelegateTest.moc"
