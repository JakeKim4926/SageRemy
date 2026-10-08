#include "ui/widgets/SageTableView.h"

#include <QColor>
#include <QImage>
#include <QObject>
#include <QPoint>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QString>
#include <QTest>

class SageTableViewTest : public QObject
{
    Q_OBJECT

private slots:
    void footerLineOverlapShortensOnlyLastRow();
    void footerLineOverlapFollowsInsertedAndRemovedRows();
    void footerLineOverlapOffRestoresRowHeights();
    void rowAreaHeightFollowsFooterLineOverlap();
    void rowSeparatorSkipsLastRowWhenFooterLineOverlaps();

private:
    static void fillRows(QStandardItemModel& model, int rowCount);
};

void SageTableViewTest::fillRows(QStandardItemModel& model, int rowCount)
{
    model.clear();
    for (int row = 0; row < rowCount; ++row) {
        model.appendRow(new QStandardItem(QString::number(row)));
    }
}

void SageTableViewTest::footerLineOverlapShortensOnlyLastRow()
{
    QStandardItemModel model;
    SageTableView tableView;
    tableView.setModel(&model);
    fillRows(model, 4);
    QCOMPARE(tableView.rowHeight(3), 34);
    QVERIFY(tableView.hasRowBottomLine(3));

    tableView.setFooterLineOverlap(true);

    QCOMPARE(tableView.rowHeight(0), 34);
    QCOMPARE(tableView.rowHeight(2), 34);
    QCOMPARE(tableView.rowHeight(3), 33);
    QVERIFY(tableView.hasRowBottomLine(2));
    QVERIFY(!tableView.hasRowBottomLine(3));
}

void SageTableViewTest::footerLineOverlapFollowsInsertedAndRemovedRows()
{
    QStandardItemModel model;
    SageTableView tableView;
    tableView.setFooterLineOverlap(true);
    tableView.setModel(&model);
    fillRows(model, 3);
    QCOMPARE(tableView.rowHeight(2), 33);

    model.appendRow(new QStandardItem(QStringLiteral("added")));
    QCOMPARE(tableView.rowHeight(2), 34);
    QCOMPARE(tableView.rowHeight(3), 33);
    QVERIFY(tableView.hasRowBottomLine(2));
    QVERIFY(!tableView.hasRowBottomLine(3));

    model.removeRow(3);
    QCOMPARE(tableView.rowHeight(2), 33);
    QVERIFY(!tableView.hasRowBottomLine(2));
}

void SageTableViewTest::footerLineOverlapOffRestoresRowHeights()
{
    QStandardItemModel model;
    SageTableView tableView;
    tableView.setModel(&model);
    fillRows(model, 3);
    tableView.setFooterLineOverlap(true);

    tableView.setFooterLineOverlap(false);

    QCOMPARE(tableView.rowHeight(2), 34);
    QVERIFY(tableView.hasRowBottomLine(2));
}

void SageTableViewTest::rowAreaHeightFollowsFooterLineOverlap()
{
    SageTableView tableView;
    QCOMPARE(tableView.rowAreaHeight(4), 36 + 34 * 4);

    tableView.setFooterLineOverlap(true);

    QCOMPARE(tableView.rowAreaHeight(4), 36 + 34 * 4 - 1);
    QCOMPARE(tableView.rowAreaHeight(0), 36);
}

void SageTableViewTest::rowSeparatorSkipsLastRowWhenFooterLineOverlaps()
{
    QStandardItemModel model;
    SageTableView tableView;
    tableView.setModel(&model);
    fillRows(model, 4);
    tableView.setRowSeparator(true);
    tableView.setFooterLineOverlap(true);
    tableView.resize(300, 300);
    tableView.show();
    QVERIFY(QTest::qWaitForWindowExposed(&tableView));
    const QImage image = tableView.grab().toImage();
    const int x = tableView.columnWidth(0) - 2;

    const QPoint secondLastRowBottom =
        tableView.viewport()->mapTo(&tableView, QPoint(x, tableView.rowViewportPosition(2) + 33));
    QCOMPARE(image.pixelColor(secondLastRowBottom), QColor(237, 232, 224));
    const QPoint lastRowBottom =
        tableView.viewport()->mapTo(&tableView, QPoint(x, tableView.rowViewportPosition(3) + 32));
    QCOMPARE(image.pixelColor(lastRowBottom), QColor(250, 248, 244));
}

QTEST_MAIN(SageTableViewTest)
#include "SageTableViewTest.moc"
