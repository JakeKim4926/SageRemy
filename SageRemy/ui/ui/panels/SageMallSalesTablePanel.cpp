#include "ui/panels/SageMallSalesTablePanel.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "ui/models/SageMallSalesTableModel.h"
#include "ui/models/SageResultTotalCell.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageMallSalesTableDelegate.h"
#include "ui/widgets/SageTableTotalBar.h"
#include "ui/widgets/SageTableView.h"
#include "ui/widgets/SageTitledCard.h"

#include <QAbstractItemView>
#include <QFrame>
#include <QHeaderView>
#include <QModelIndex>
#include <QVBoxLayout>

SageMallSalesTablePanel::SageMallSalesTablePanel(QWidget* parent)
    : QWidget(parent)
{
    createWidgets();
    createLayout();
    connectSignals();
}

void SageMallSalesTablePanel::setPeriodRange(const SageSalesPeriodRange& range)
{
    m_model->setPeriodRange(range);
}

void SageMallSalesTablePanel::setSettingsFilePath(const QString& filePath)
{
    m_model->setSettingsFilePath(filePath);
}

void SageMallSalesTablePanel::setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses)
{
    m_model->setData(summary, statuses);
}

void SageMallSalesTablePanel::onModelReset()
{
    applyMessageCells();
    m_card->setNote(m_model->noteText());
    updateTotalBarCells();
}

void SageMallSalesTablePanel::onTableViewColumnPositionsChanged()
{
    updateTotalBarCells();
}

void SageMallSalesTablePanel::createWidgets()
{
    m_card = new SageTitledCard(SAGE_UI_SALES_TABLE_TITLE, SAGE_DASH_TABLE_HEADER_GAP, this);

    m_model = new SageMallSalesTableModel(this);
    m_delegate = new SageMallSalesTableDelegate(this);
    m_tableView = new SageTableView(m_card);
    m_tableView->setModel(m_model);
    m_tableView->setItemDelegate(m_delegate);
    m_tableView->setFrameShape(QFrame::NoFrame);
    m_tableView->setSelectionMode(QAbstractItemView::NoSelection);
    m_tableView->setFocusPolicy(Qt::NoFocus);
    m_tableView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_tableView->setFooterLineOverlap(true);
    m_tableView->setFixedHeight(m_tableView->contentHeightForRows(static_cast<int>(SAGE_MALLS.size())));
    m_tableView->setColumnSpecs({
        {SAGE_DASH_RANK_WIDTH, false},
        {SAGE_DASH_MALL_WIDTH, true},
        {SAGE_DASH_VALUE_WIDTH, false},
        {SAGE_DASH_SHARE_WIDTH, false},
        {SAGE_DASH_VALUE_WIDTH, false},
        {SAGE_DASH_DELTA_WIDTH, false},
        {SAGE_DASH_DELTA_WIDTH, false},
    });
    m_totalBar = new SageTableTotalBar(m_card);
}

void SageMallSalesTablePanel::createLayout()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    layout->setSpacing(SAGE_NO_MARGIN);
    layout->addWidget(m_card);
    m_card->addBodyWidget(m_tableView);
    m_card->addBodyWidget(m_totalBar);
}

void SageMallSalesTablePanel::connectSignals()
{
    connect(m_model, &SageMallSalesTableModel::modelReset, this, &SageMallSalesTablePanel::onModelReset);
    connect(m_delegate, &SageMallSalesTableDelegate::openFolderRequested, this,
            &SageMallSalesTablePanel::openSettingsFolderRequested);
    connect(m_delegate, &SageMallSalesTableDelegate::errorDetailRequested, this,
            &SageMallSalesTablePanel::errorDetailRequested);
    connect(m_tableView, &SageTableView::columnPositionsChanged, this,
            &SageMallSalesTablePanel::onTableViewColumnPositionsChanged);
}

void SageMallSalesTablePanel::applyMessageCells()
{
    const int valueColumn = static_cast<int>(SageMallSalesColumn::Value);
    const int messageColumnSpan = static_cast<int>(SageMallSalesColumn::State) - valueColumn;
    m_tableView->clearSpans();
    for (int row = SAGE_FIRST_INDEX; row < m_model->rowCount(); ++row) {
        const QModelIndex valueIndex = m_model->index(row, valueColumn);
        if (valueIndex.data(static_cast<int>(SageMallSalesRole::IsMessage)).toBool()) {
            m_tableView->setSpan(row, valueColumn, SAGE_TABLE_SINGLE_ROW_SPAN, messageColumnSpan);
        }
    }
}

void SageMallSalesTablePanel::updateTotalBarCells()
{
    const QHeaderView* header = m_tableView->horizontalHeader();
    const int tableLeft = m_tableView->geometry().left() - m_totalBar->geometry().left() + m_tableView->frameWidth();
    const QList<SageResultTotalCell> totalCells = m_model->totalCells();
    QList<SageTableTotalBarCell> barCells;
    for (const SageResultTotalCell& cell : totalCells) {
        const SageColumnAlign align = static_cast<SageMallSalesColumn>(cell.m_column) == SageMallSalesColumn::Mall
                                          ? SageColumnAlign::Left
                                          : SageColumnAlign::Right;
        barCells.append({cell.m_text, tableLeft + header->sectionViewportPosition(cell.m_column),
                         header->sectionSize(cell.m_column), align, cell.m_role});
    }
    m_totalBar->setCells(barCells);
}
