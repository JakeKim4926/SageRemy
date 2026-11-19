#include "ui/widgets/SageTableView.h"

#include <QObject>
#include <QSortFilterProxyModel>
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
    void footerLineOverlapFollowsSortedRows();
    void contentHeightForRowsFollowsFooterLineOverlap();
    void replacedModelNoLongerClearsHoveredRow();
    void clearedModelNoLongerClearsHoveredRow();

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

void SageTableViewTest::footerLineOverlapFollowsSortedRows()
{
    QStandardItemModel model;
    fillRows(model, 3);
    QSortFilterProxyModel proxyModel;
    proxyModel.setSourceModel(&model);
    SageTableView tableView;
    tableView.setFooterLineOverlap(true);
    tableView.setModel(&proxyModel);
    QCOMPARE(tableView.rowHeight(2), 33);

    proxyModel.sort(0, Qt::DescendingOrder);

    QCOMPARE(proxyModel.index(2, 0).data().toString(), QStringLiteral("0"));
    QCOMPARE(tableView.rowHeight(0), 34);
    QCOMPARE(tableView.rowHeight(1), 34);
    QCOMPARE(tableView.rowHeight(2), 33);
}

void SageTableViewTest::contentHeightForRowsFollowsFooterLineOverlap()
{
    SageTableView tableView;
    QCOMPARE(tableView.contentHeightForRows(4), 36 + 34 * 4);

    tableView.setFooterLineOverlap(true);

    QCOMPARE(tableView.contentHeightForRows(4), 36 + 34 * 4 - 1);
    QCOMPARE(tableView.contentHeightForRows(0), 36);
}

void SageTableViewTest::replacedModelNoLongerClearsHoveredRow()
{
    QStandardItemModel previousModel;
    fillRows(previousModel, 3);
    QStandardItemModel currentModel;
    fillRows(currentModel, 3);
    SageTableView tableView;
    tableView.setModel(&previousModel);
    tableView.setModel(&currentModel);
    emit tableView.entered(currentModel.index(1, 0));
    QCOMPARE(tableView.hoveredRow(), 1);

    fillRows(previousModel, 2);
    previousModel.appendRow(new QStandardItem(QStringLiteral("added")));

    QCOMPARE(tableView.hoveredRow(), 1);

    fillRows(currentModel, 2);

    QCOMPARE(tableView.hoveredRow(), -1);
}

void SageTableViewTest::clearedModelNoLongerClearsHoveredRow()
{
    QStandardItemModel previousModel;
    fillRows(previousModel, 3);
    SageTableView tableView;
    tableView.setModel(&previousModel);
    emit tableView.entered(previousModel.index(1, 0));
    tableView.setModel(nullptr);

    fillRows(previousModel, 2);

    QCOMPARE(tableView.hoveredRow(), 1);
}

QTEST_MAIN(SageTableViewTest)
#include "SageTableViewTest.moc"
