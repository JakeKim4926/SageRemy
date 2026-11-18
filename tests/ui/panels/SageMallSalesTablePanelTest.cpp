#include "ui/panels/SageMallSalesTablePanel.h"

#include "SageTestDashboardSales.h"
#include "SageTestTablePixels.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBasis.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/models/SageMallSalesTableModel.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageTableTotalBar.h"
#include "ui/widgets/SageTableView.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
#include <QDate>
#include <QFont>
#include <QHeaderView>
#include <QImage>
#include <QList>
#include <QObject>
#include <QPainter>
#include <QPixmap>
#include <QPoint>
#include <QRect>
#include <QScreen>
#include <QScrollBar>
#include <QSignalSpy>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QWidget>
#include <QtGlobal>

using SageTestDashboardSales::allStatuses;
using SageTestDashboardSales::designMonthSales;
using SageTestDashboardSales::designMonthSalesOf;
using SageTestDashboardSales::makeStatus;
using SageTestDashboardSales::statusesOf;
using SageTestTablePixels::headerSectionRect;
using SageTestTablePixels::inkBounds;
using SageTestTablePixels::isPaddingInk;

namespace {

const SageLabel* findLabel(const SageMallSalesTablePanel& panel, SageLabel::SageLabelVariant variant)
{
    const QList<SageLabel*> labels = panel.findChildren<SageLabel*>();
    for (const SageLabel* label : labels) {
        if (label->variant() == variant) {
            return label;
        }
    }
    return nullptr;
}

QStringList totalTexts(const SageMallSalesTablePanel& panel)
{
    QStringList texts;
    const QList<SageTableTotalBarCell>& cells = panel.findChild<SageTableTotalBar*>()->cells();
    for (const SageTableTotalBarCell& cell : cells) {
        texts.append(cell.m_text);
    }
    return texts;
}

int nearColorCount(const QImage& image, const QRect& area, const QColor& color)
{
    int count = 0;
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            const QColor pixel = image.pixelColor(x, y);
            if (qAbs(pixel.red() - color.red()) <= 6 && qAbs(pixel.green() - color.green()) <= 6 &&
                qAbs(pixel.blue() - color.blue()) <= 6) {
                ++count;
            }
        }
    }
    return count;
}

QRect actionButtonArea(const QRect& messageCell)
{
    return QRect(messageCell.right() - 6 - 80, messageCell.top(), 80, messageCell.height());
}

QColor screenPixel(const QWidget& widget, const QPoint& point)
{
    const QWidget* window = widget.window();
    return widget.screen()->grabWindow(window->winId()).toImage().pixelColor(widget.mapTo(window, point));
}

int inkAmount(const QImage& image, const QRect& area, const QColor& background)
{
    int amount = 0;
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            amount += qMax(0, background.lightness() - image.pixelColor(x, y).lightness());
        }
    }
    return amount;
}

int referenceInk(const QString& text, int weight, const QColor& color, const QColor& background)
{
    QImage image(QSize(400, 40), QImage::Format_RGB32);
    image.fill(background);
    QPainter painter(&image);
    QFont font(QStringLiteral("Pretendard"));
    font.setWeight(static_cast<QFont::Weight>(weight));
    font.setPixelSize(13);
    painter.setFont(font);
    painter.setPen(color);
    painter.drawText(image.rect(), Qt::AlignCenter, text);
    painter.end();
    return inkAmount(image, image.rect(), background);
}

bool isSemiBoldInk(int ink, const QString& text, const QColor& color, const QColor& background)
{
    const int semiBoldGap = qAbs(ink - referenceInk(text, 600, color, background));
    return semiBoldGap < qAbs(ink - referenceInk(text, 400, color, background)) &&
           semiBoldGap <= qAbs(ink - referenceInk(text, 700, color, background));
}

QString semiBoldInkReport(int ink, const QString& text, const QColor& color, const QColor& background)
{
    return QStringLiteral("ink %1, regular %2, semiBold %3, bold %4")
        .arg(ink)
        .arg(referenceInk(text, 400, color, background))
        .arg(referenceInk(text, 600, color, background))
        .arg(referenceInk(text, 700, color, background));
}

}

class SageMallSalesTablePanelTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void designMonthShowsTitleNoteAndTotals();
    void noNormalMallClearsNoteAndShowsZeroTotal();
    void unlinkedRowMergesCellsAndOpensFolder();
    void folderButtonFaceFollowsRowBackground();
    void folderButtonPressEndsWhenReleasedOnAnotherRow();
    void errorRowDetailButtonRequestsThatMall();
    void rowsAreNotSelectable();
    void totalBarFollowsColumnPositions();
    void drawsTitleRowAndStripedRows();
    void headerLabelsFollowColumnAlignmentInSemiBold();
    void totalBarTextIsSemiBold();

private:
    static void showPanel(SageMallSalesTablePanel& panel);
    static void showUnlinkedCoupang(SageMallSalesTablePanel& panel);
    static QRect messageCellRect(const SageTableView& tableView, int row);
};

void SageMallSalesTablePanelTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

void SageMallSalesTablePanelTest::showPanel(SageMallSalesTablePanel& panel)
{
    panel.resize(1171, panel.sizeHint().height());
    panel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&panel));
}

void SageMallSalesTablePanelTest::showUnlinkedCoupang(SageMallSalesTablePanel& panel)
{
    panel.setSettingsFilePath(QStringLiteral("/home/sage/.local/share/Sage/SageRemy/sageremy.ini"));
    panel.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Cafe24, SageMall::Kurly}),
                                   SageSalesPeriodRange()),
                  statusesOf(SageMallSalesState::Normal, SageMallSalesState::Unlinked, SageMallSalesState::Normal,
                             SageMallSalesState::Normal));
    showPanel(panel);
}

QRect SageMallSalesTablePanelTest::messageCellRect(const SageTableView& tableView, int row)
{
    return tableView.visualRect(tableView.model()->index(row, static_cast<int>(SageMallSalesColumn::Value)));
}

void SageMallSalesTablePanelTest::designMonthShowsTitleNoteAndTotals()
{
    SageMallSalesTablePanel panel;
    panel.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    panel.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    showPanel(panel);

    QCOMPARE(panel.sizeHint().height(), 251);
    QCOMPARE(findLabel(panel, SageLabel::SageLabelVariant::Section)->text(), QStringLiteral("쇼핑몰별 상세"));
    QCOMPARE(findLabel(panel, SageLabel::SageLabelVariant::SecondaryCaption)->text(),
             QStringLiteral("금액은 원 단위 전체 표기"));
    QCOMPARE(totalTexts(panel),
             QStringList({QStringLiteral("합계 · 4곳"), QStringLiteral("1,151,745,578"), QStringLiteral("100.0%"),
                          QStringLiteral("1,069,831,487"), QStringLiteral("▲ 7.7%")}));
    const SageTableView* tableView = panel.findChild<SageTableView*>();
    QCOMPARE(tableView->model()->headerData(static_cast<int>(SageMallSalesColumn::Previous), Qt::Horizontal).toString(),
             QStringLiteral("이전 30일"));
    QCOMPARE(tableView->height(), 36 + 34 * 4 - 1);
}

void SageMallSalesTablePanelTest::noNormalMallClearsNoteAndShowsZeroTotal()
{
    SageMallSalesTablePanel panel;
    panel.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    panel.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, {}, SageSalesPeriodRange()),
                  allStatuses(SageMallSalesState::Error, QStringLiteral("네트워크 연결 실패")));
    showPanel(panel);

    QCOMPARE(findLabel(panel, SageLabel::SageLabelVariant::SecondaryCaption)->text(), QString());
    QCOMPARE(totalTexts(panel), QStringList({QStringLiteral("합계 · 0곳"), QStringLiteral("—"), QStringLiteral("—"),
                                             QStringLiteral("—")}));
    const SageTableView* tableView = panel.findChild<SageTableView*>();
    QCOMPARE(tableView->columnSpan(0, static_cast<int>(SageMallSalesColumn::Value)), 4);
    QCOMPARE(tableView->columnSpan(3, static_cast<int>(SageMallSalesColumn::Value)), 4);
}

void SageMallSalesTablePanelTest::unlinkedRowMergesCellsAndOpensFolder()
{
    SageMallSalesTablePanel panel;
    QSignalSpy folderSpy(&panel, &SageMallSalesTablePanel::openSettingsFolderRequested);
    showUnlinkedCoupang(panel);

    const SageTableView* tableView = panel.findChild<SageTableView*>();
    QCOMPARE(tableView->columnSpan(3, static_cast<int>(SageMallSalesColumn::Value)), 4);
    QCOMPARE(tableView->columnSpan(0, static_cast<int>(SageMallSalesColumn::Value)), 1);
    QVERIFY(panel.findChildren<SageButton*>().isEmpty());
    QCOMPARE(findLabel(panel, SageLabel::SageLabelVariant::SecondaryCaption)->text(),
             QStringLiteral("쿠팡 윙 제외 — 합계 · 비중 · 순위는 3곳 기준"));

    const QRect messageCell = messageCellRect(*tableView, 3);
    QCOMPARE(messageCell.width(), 160 + 120 + 160 + 110);
    const QImage image = tableView->viewport()->grab().toImage();
    QVERIFY(nearColorCount(image, actionButtonArea(messageCell), QColor(154, 107, 63)) > 0);
    QCOMPARE(nearColorCount(image, actionButtonArea(messageCell), QColor(110, 101, 91)), 0);
    QTest::mouseClick(tableView->viewport(), Qt::LeftButton, {},
                      QPoint(messageCell.left() + 10, messageCell.center().y()));
    QCOMPARE(folderSpy.count(), 0);
    QTest::mouseClick(tableView->viewport(), Qt::LeftButton, {},
                      QPoint(messageCell.right() - 6 - 40, messageCell.center().y()));
    QCOMPARE(folderSpy.count(), 1);
}

void SageMallSalesTablePanelTest::folderButtonFaceFollowsRowBackground()
{
    SageMallSalesTablePanel panel;
    QSignalSpy folderSpy(&panel, &SageMallSalesTablePanel::openSettingsFolderRequested);
    showUnlinkedCoupang(panel);
    const SageTableView* tableView = panel.findChild<SageTableView*>();
    QWidget* viewport = tableView->viewport();
    const QRect messageCell = messageCellRect(*tableView, 3);
    const QPoint faceProbe(messageCell.right() - 6 - 2, messageCell.top() + 4);
    const QPoint buttonPoint(messageCell.right() - 6 - 40, messageCell.center().y());

    QCOMPARE(viewport->grab().toImage().pixelColor(faceProbe), QColor(250, 248, 244));

    QTest::mouseMove(viewport, messageCell.center());
    QTest::qWait(50);
    QCOMPARE(viewport->grab().toImage().pixelColor(faceProbe), QColor(248, 241, 230));

    QTest::mousePress(viewport, Qt::LeftButton, {}, buttonPoint);
    QCOMPARE(viewport->grab().toImage().pixelColor(faceProbe), QColor(242, 238, 231));
    QCOMPARE(folderSpy.count(), 0);

    QTest::mouseRelease(viewport, Qt::LeftButton, {}, buttonPoint);
    QCOMPARE(folderSpy.count(), 1);
    QCOMPARE(viewport->grab().toImage().pixelColor(faceProbe), QColor(248, 241, 230));
}

void SageMallSalesTablePanelTest::folderButtonPressEndsWhenReleasedOnAnotherRow()
{
    SageMallSalesTablePanel panel;
    QSignalSpy folderSpy(&panel, &SageMallSalesTablePanel::openSettingsFolderRequested);
    showUnlinkedCoupang(panel);
    const SageTableView* tableView = panel.findChild<SageTableView*>();
    QWidget* viewport = tableView->viewport();
    const QRect messageCell = messageCellRect(*tableView, 3);
    const QPoint faceProbe(messageCell.right() - 6 - 2, messageCell.top() + 4);
    const QPoint buttonPoint(messageCell.right() - 6 - 40, messageCell.center().y());
    const QPoint otherRowPoint = messageCellRect(*tableView, 0).center();

    QTest::mouseMove(viewport, buttonPoint);
    QTest::mousePress(viewport, Qt::LeftButton, {}, buttonPoint);
    QTRY_COMPARE(screenPixel(*viewport, faceProbe), QColor(242, 238, 231));

    QTest::mouseMove(viewport, otherRowPoint);
    QTest::mouseRelease(viewport, Qt::LeftButton, {}, otherRowPoint);
    QTRY_COMPARE(screenPixel(*viewport, faceProbe), QColor(250, 248, 244));
    QCOMPARE(viewport->grab().toImage().pixelColor(faceProbe), QColor(250, 248, 244));
    QCOMPARE(folderSpy.count(), 0);
}

void SageMallSalesTablePanelTest::errorRowDetailButtonRequestsThatMall()
{
    SageMallSalesTablePanel panel;
    QSignalSpy folderSpy(&panel, &SageMallSalesTablePanel::openSettingsFolderRequested);
    QSignalSpy detailSpy(&panel, &SageMallSalesTablePanel::errorDetailRequested);
    panel.setData(SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{},
                                   designMonthSalesOf({SageMall::Naver, SageMall::Coupang, SageMall::Kurly}),
                                   SageSalesPeriodRange()),
                  {makeStatus(SageMall::Naver, SageMallSalesState::Normal),
                   makeStatus(SageMall::Coupang, SageMallSalesState::Normal),
                   makeStatus(SageMall::Cafe24, SageMallSalesState::Error, QStringLiteral("인증 만료 (HTTP 401)")),
                   makeStatus(SageMall::Kurly, SageMallSalesState::Normal)});
    showPanel(panel);
    const SageTableView* tableView = panel.findChild<SageTableView*>();
    const QRect messageCell = messageCellRect(*tableView, 3);
    QCOMPARE(tableView->model()->index(3, static_cast<int>(SageMallSalesColumn::Mall)).data().toString(),
             QStringLiteral("CAFE24 자사몰"));
    const QImage image = tableView->viewport()->grab().toImage();
    QVERIFY(nearColorCount(image, actionButtonArea(messageCell), QColor(154, 107, 63)) > 0);
    QCOMPARE(nearColorCount(image, actionButtonArea(messageCell), QColor(110, 101, 91)), 0);

    QTest::mouseClick(tableView->viewport(), Qt::LeftButton, {},
                      QPoint(messageCell.left() + 10, messageCell.center().y()));
    QCOMPARE(detailSpy.count(), 0);
    QTest::mouseClick(tableView->viewport(), Qt::LeftButton, {},
                      QPoint(messageCell.right() - 6 - 40, messageCell.center().y()));

    QCOMPARE(detailSpy.count(), 1);
    QCOMPARE(detailSpy.at(0).at(0).value<SageMall>(), SageMall::Cafe24);
    QCOMPARE(folderSpy.count(), 0);
}

void SageMallSalesTablePanelTest::rowsAreNotSelectable()
{
    SageMallSalesTablePanel panel;
    panel.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    const SageTableView* tableView = panel.findChild<SageTableView*>();

    QCOMPARE(tableView->selectionMode(), QAbstractItemView::NoSelection);
}

void SageMallSalesTablePanelTest::totalBarFollowsColumnPositions()
{
    SageMallSalesTablePanel panel;
    panel.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    showPanel(panel);
    SageTableView* tableView = panel.findChild<SageTableView*>();
    const SageTableTotalBar* totalBar = panel.findChild<SageTableTotalBar*>();
    QSignalSpy columnSpy(tableView, &SageTableView::columnPositionsChanged);
    QCOMPARE(totalBar->cells().at(1).m_left, 56 + 453);

    panel.resize(1300, panel.height());
    QTRY_COMPARE(totalBar->cells().at(1).m_left, 56 + 582);
    QVERIFY(columnSpy.count() > 0);

    panel.resize(800, panel.height());
    QTRY_COMPARE(totalBar->cells().at(1).m_left, 56 + 160);
    QScrollBar* scrollBar = tableView->horizontalScrollBar();
    QVERIFY(scrollBar->maximum() > scrollBar->minimum());
    scrollBar->setValue(scrollBar->maximum());
    const int valueLeft =
        tableView->horizontalHeader()->sectionViewportPosition(static_cast<int>(SageMallSalesColumn::Value));
    QVERIFY(valueLeft < 56 + 160);
    QCOMPARE(totalBar->cells().at(1).m_left, valueLeft);
}

void SageMallSalesTablePanelTest::drawsTitleRowAndStripedRows()
{
    SageMallSalesTablePanel panel;
    panel.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    showPanel(panel);
    const QImage image = panel.grab().toImage();
    const int firstRowTop = 1 + 37 + 1 + 36;

    QCOMPARE(image.pixelColor(3, 20), QColor(242, 238, 231));
    QCOMPARE(image.pixelColor(3, firstRowTop + 3), QColor(255, 255, 255));
    QCOMPARE(image.pixelColor(3, firstRowTop + 34 + 3), QColor(250, 248, 244));
    QCOMPARE(image.pixelColor(3, firstRowTop + 34 - 1), QColor(237, 232, 224));
    QCOMPARE(image.pixelColor(3, firstRowTop + 34 * 3 - 1), QColor(237, 232, 224));
    QCOMPARE(image.pixelColor(3, firstRowTop + 34 * 3 + 32), QColor(250, 248, 244));
    QCOMPARE(image.pixelColor(3, firstRowTop + 34 * 3 + 33), QColor(220, 214, 205));
    QCOMPARE(image.pixelColor(3, firstRowTop + 34 * 3 + 34), QColor(242, 238, 231));
    QCOMPARE(image.height(), 251);
}

void SageMallSalesTablePanelTest::headerLabelsFollowColumnAlignmentInSemiBold()
{
    SageMallSalesTablePanel panel;
    panel.setPeriodRange(SageSalesPeriodRange::fromRecentDays(30, QDate(2026, 10, 7)));
    panel.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    showPanel(panel);
    QHeaderView* header = panel.findChild<SageTableView*>()->horizontalHeader();
    const QImage image = header->grab().toImage();
    const QColor face(242, 238, 231);
    const QColor text(110, 101, 91);

    QCOMPARE(image.pixelColor(3, header->height() - 1), QColor(228, 223, 215));
    QCOMPARE(image.pixelColor(3, header->height() - 2), face);

    const QRect rankSection = headerSectionRect(*header, static_cast<int>(SageMallSalesColumn::Rank));
    const QRect rankInk = inkBounds(image, rankSection, face);
    QVERIFY(qAbs(rankInk.center().x() - rankSection.center().x()) <= 1);

    const QRect mallSection = headerSectionRect(*header, static_cast<int>(SageMallSalesColumn::Mall));
    const int mallLeftGap = inkBounds(image, mallSection, face).left() - mallSection.left();
    QVERIFY2(isPaddingInk(mallLeftGap), qPrintable(QString::number(mallLeftGap)));

    const QRect valueSection = headerSectionRect(*header, static_cast<int>(SageMallSalesColumn::Value));
    const int valueRightGap = valueSection.right() - inkBounds(image, valueSection, face).right();
    QVERIFY2(isPaddingInk(valueRightGap), qPrintable(QString::number(valueRightGap)));

    const int mallInk = inkAmount(image, mallSection, face);
    QVERIFY2(isSemiBoldInk(mallInk, QStringLiteral("쇼핑몰"), text, face),
             qPrintable(semiBoldInkReport(mallInk, QStringLiteral("쇼핑몰"), text, face)));
    const int valueInk = inkAmount(image, valueSection, face);
    QVERIFY2(isSemiBoldInk(valueInk, QStringLiteral("총매출 (원)"), text, face),
             qPrintable(semiBoldInkReport(valueInk, QStringLiteral("총매출 (원)"), text, face)));
}

void SageMallSalesTablePanelTest::totalBarTextIsSemiBold()
{
    SageMallSalesTablePanel panel;
    panel.setData(
        SageSalesSummary(SageSalesMetric::Revenue, SageSalesBasis{}, designMonthSales(), SageSalesPeriodRange()),
        allStatuses(SageMallSalesState::Normal));
    showPanel(panel);
    SageTableTotalBar* totalBar = panel.findChild<SageTableTotalBar*>();
    const QImage image = totalBar->grab().toImage();
    const QColor face(242, 238, 231);
    const SageTableTotalBarCell& labelCell = totalBar->cells().at(0);
    const QRect labelArea(labelCell.m_left, 1, labelCell.m_width, totalBar->height() - 1);

    QCOMPARE(labelCell.m_text, QStringLiteral("합계 · 4곳"));
    const int labelInk = inkAmount(image, labelArea, face);
    QVERIFY2(isSemiBoldInk(labelInk, labelCell.m_text, QColor(110, 101, 91), face),
             qPrintable(semiBoldInkReport(labelInk, labelCell.m_text, QColor(110, 101, 91), face)));
}

QTEST_MAIN(SageMallSalesTablePanelTest)

#include "SageMallSalesTablePanelTest.moc"
