#include "ui/models/SageMallSalesTableModel.h"

#include "SageDefine.h"
#include "core/dashboard/SageSalesFormatter.h"

#include <QDir>
#include <QStringList>

#include <algorithm>

SageMallSalesTableModel::SageMallSalesTableModel(QObject* parent)
    : QAbstractTableModel(parent)
{
}

void SageMallSalesTableModel::setPeriodRange(const SageSalesPeriodRange& range)
{
    m_range = range;
    emit headerDataChanged(Qt::Horizontal, static_cast<int>(SageMallSalesColumn::Previous),
                           static_cast<int>(SageMallSalesColumn::Previous));
}

void SageMallSalesTableModel::setSettingsFilePath(const QString& filePath)
{
    beginResetModel();
    m_settingsFilePath = filePath;
    endResetModel();
}

void SageMallSalesTableModel::setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses)
{
    beginResetModel();
    m_summary = summary;
    m_board = SageMallSalesBoard(summary, statuses);
    m_rows = m_board.rankedRows();
    endResetModel();
    emit headerDataChanged(Qt::Horizontal, static_cast<int>(SageMallSalesColumn::Rank),
                           static_cast<int>(SageMallSalesColumn::State));
}

QString SageMallSalesTableModel::noteText() const
{
    const int dataMallCount = m_board.dataMallCount();
    if (dataMallCount == SAGE_SALES_MALL_COUNT_NONE) {
        return QString();
    }
    const QString note = baseNoteText(dataMallCount);
    if (!hasRefundUndeductedData()) {
        return note;
    }
    return note.isEmpty() ? SAGE_UI_SALES_TABLE_NOTE_REFUND_UNDEDUCTED
                          : SAGE_UI_SALES_PAIR_FORMAT.arg(note, SAGE_UI_SALES_TABLE_NOTE_REFUND_UNDEDUCTED);
}

QString SageMallSalesTableModel::baseNoteText(int dataMallCount) const
{
    const QList<SageMall> noDataMalls = m_board.noDataMalls();
    if (!noDataMalls.isEmpty()) {
        return SAGE_UI_SALES_TABLE_NOTE_EXCLUDED_FORMAT.arg(SageSalesFormatter::joinedMallShortNames(noDataMalls))
            .arg(dataMallCount);
    }
    return metric() == SageSalesMetric::Revenue ? SAGE_UI_SALES_TABLE_NOTE_FULL_DIGITS : QString();
}

QList<SageResultTotalCell> SageMallSalesTableModel::totalCells() const
{
    const SageSalesMetric salesMetric = metric();
    const int dataMallCount = m_board.dataMallCount();
    QList<SageResultTotalCell> cells;
    cells.append({static_cast<int>(SageMallSalesColumn::Mall),
                  SageSalesFormatter::totalLabel(salesMetric, dataMallCount), SageResultTotalRole::Label});
    if (!m_summary.has_value() || dataMallCount == SAGE_SALES_MALL_COUNT_NONE) {
        cells.append(
            {static_cast<int>(SageMallSalesColumn::Value), SAGE_UI_AMOUNT_EMPTY_MARK, SageResultTotalRole::Muted});
        cells.append(
            {static_cast<int>(SageMallSalesColumn::Share), SAGE_UI_AMOUNT_EMPTY_MARK, SageResultTotalRole::Amount});
        cells.append(
            {static_cast<int>(SageMallSalesColumn::Previous), SAGE_UI_AMOUNT_EMPTY_MARK, SageResultTotalRole::Label});
        return cells;
    }
    const bool isRefreshing = m_board.isRefreshing();
    cells.append({static_cast<int>(SageMallSalesColumn::Value),
                  SageSalesFormatter::formatValue(salesMetric, m_summary->total()),
                  isRefreshing ? SageResultTotalRole::Muted : SageResultTotalRole::AmountHighlight});
    cells.append({static_cast<int>(SageMallSalesColumn::Share),
                  SageSalesSummary::isAdditiveMetric(salesMetric)
                      ? SageSalesFormatter::formatSharePercent(SAGE_PERCENT_SCALE)
                      : SAGE_UI_AMOUNT_EMPTY_MARK,
                  SageResultTotalRole::Amount});
    cells.append({static_cast<int>(SageMallSalesColumn::Previous),
                  SageSalesFormatter::formatValue(salesMetric, m_summary->previousTotal()),
                  SageResultTotalRole::Label});
    cells.append({static_cast<int>(SageMallSalesColumn::Delta),
                  SageSalesFormatter::formatSummaryDelta(*m_summary, m_summary->totalChange()), totalDeltaRole()});
    return cells;
}

int SageMallSalesTableModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? SAGE_MODEL_CHILD_COUNT_NONE : static_cast<int>(m_rows.size());
}

int SageMallSalesTableModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? SAGE_MODEL_CHILD_COUNT_NONE : static_cast<int>(SageMallSalesColumn::Count);
}

QVariant SageMallSalesTableModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const SageMallSalesBoardRow& row = m_rows.at(index.row());
    const SageMallSalesColumn column = static_cast<SageMallSalesColumn>(index.column());
    const bool isMessageCell = column == SageMallSalesColumn::Value && isMessageRow(row);
    switch (role) {
    case Qt::DisplayRole:
        return isMessageCell ? messageCause(row) : displayText(row, column);
    case Qt::ToolTipRole:
        return isMessageCell ? messageToolTip(row) : QString();
    case Qt::TextAlignmentRole:
        return QVariant::fromValue((isMessageCell ? Qt::AlignLeft : columnAlignment(column)) | Qt::AlignVCenter);
    case static_cast<int>(SageMallSalesRole::Mall):
        return QVariant::fromValue(row.m_status.m_mall);
    case static_cast<int>(SageMallSalesRole::State):
        return QVariant::fromValue(row.m_status.m_state);
    case static_cast<int>(SageMallSalesRole::HasData):
        return row.m_hasData;
    case static_cast<int>(SageMallSalesRole::DeltaDirection):
        return QVariant::fromValue(row.m_hasData
                                       ? SageSalesFormatter::summaryDeltaDirection(*m_summary, row.m_entry.m_change)
                                       : SageSalesDeltaDirection::Flat);
    case static_cast<int>(SageMallSalesRole::Detail):
        return isMessageCell ? messageDetailForms(row).constFirst() : QString();
    case static_cast<int>(SageMallSalesRole::DetailForms):
        return isMessageCell ? messageDetailForms(row) : QStringList();
    case static_cast<int>(SageMallSalesRole::IsMessage):
        return isMessageRow(row);
    case static_cast<int>(SageMallSalesRole::HasFolderAction):
        return isMessageCell && row.m_status.m_state == SageMallSalesState::Unlinked;
    case static_cast<int>(SageMallSalesRole::HasErrorDetailAction):
        return isMessageCell && row.m_status.m_state == SageMallSalesState::Error;
    default:
        return {};
    }
}

QVariant SageMallSalesTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::TextAlignmentRole) {
        return QVariant::fromValue(columnAlignment(static_cast<SageMallSalesColumn>(section)) | Qt::AlignVCenter);
    }
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QAbstractTableModel::headerData(section, orientation, role);
    }
    const SageSalesMetric salesMetric = metric();
    switch (static_cast<SageMallSalesColumn>(section)) {
    case SageMallSalesColumn::Rank:
        return SAGE_UI_SALES_COLUMN_RANK;
    case SageMallSalesColumn::Mall:
        return SAGE_UI_SALES_COLUMN_MALL;
    case SageMallSalesColumn::Value:
        return SAGE_UI_SALES_COLUMN_VALUE_FORMAT.arg(
            SageSalesFormatter::metricLabel(salesMetric),
            SageSalesFormatter::unitLabel(SageSalesFormatter::metricUnit(salesMetric)));
    case SageMallSalesColumn::Share:
        return SageSalesSummary::isAdditiveMetric(salesMetric) ? SAGE_UI_SALES_COLUMN_SHARE
                                                               : SAGE_UI_SALES_COLUMN_DIFFERENCE;
    case SageMallSalesColumn::Previous:
        return SageSalesFormatter::previousPeriodLabel(salesMetric, m_range);
    case SageMallSalesColumn::Delta:
        return SAGE_UI_SALES_COLUMN_DELTA;
    case SageMallSalesColumn::State:
        return SAGE_UI_SALES_COLUMN_STATE;
    case SageMallSalesColumn::Count:
        break;
    }
    return QAbstractTableModel::headerData(section, orientation, role);
}

QString SageMallSalesTableModel::displayText(const SageMallSalesBoardRow& row, SageMallSalesColumn column) const
{
    const SageSalesMetric salesMetric = metric();
    const SageSalesSummaryEntry& entry = row.m_entry;
    if (column == SageMallSalesColumn::Mall) {
        return SageSalesFormatter::mallName(row.m_status.m_mall);
    }
    if (column == SageMallSalesColumn::State) {
        return SageSalesFormatter::mallStateLabel(row.m_status);
    }
    if (!row.m_hasData) {
        return SAGE_UI_AMOUNT_EMPTY_MARK;
    }
    switch (column) {
    case SageMallSalesColumn::Rank:
        return QString::number(entry.m_rank);
    case SageMallSalesColumn::Value:
        return SageSalesFormatter::formatValue(salesMetric, entry.m_value);
    case SageMallSalesColumn::Share:
        return SageSalesSummary::isAdditiveMetric(salesMetric)
                   ? SageSalesFormatter::formatSharePercent(entry.m_sharePercent)
                   : SageSalesFormatter::formatDifference(salesMetric, entry.m_differenceFromTotal);
    case SageMallSalesColumn::Previous:
        return SageSalesFormatter::formatValue(salesMetric, entry.m_previousValue);
    case SageMallSalesColumn::Delta:
        return SageSalesFormatter::formatSummaryDelta(*m_summary, entry.m_change);
    case SageMallSalesColumn::Mall:
    case SageMallSalesColumn::State:
    case SageMallSalesColumn::Count:
        break;
    }
    return QString();
}

QString SageMallSalesTableModel::messageToolTip(const SageMallSalesBoardRow& row)
{
    const QString cause = SageSalesFormatter::mallErrorCause(row.m_status);
    if (cause.isEmpty()) {
        return QString();
    }
    return SAGE_TOOL_TIP_PLAIN_TEXT_FORMAT.arg(cause.toHtmlEscaped());
}

QString SageMallSalesTableModel::messageCause(const SageMallSalesBoardRow& row)
{
    switch (row.m_status.m_state) {
    case SageMallSalesState::Error:
        return row.m_status.m_errorCause;
    case SageMallSalesState::Unlinked:
        return SAGE_UI_SALES_UNLINKED_CAUSE;
    case SageMallSalesState::NotProvided:
        return SAGE_UI_SALES_NOT_PROVIDED_CAUSE;
    case SageMallSalesState::Normal:
    case SageMallSalesState::Loading:
    case SageMallSalesState::Refreshing:
    case SageMallSalesState::EmptyRange:
        break;
    }
    return QString();
}

QString SageMallSalesTableModel::messageDetail(const SageMallSalesBoardRow& row) const
{
    const SageMall mall = row.m_status.m_mall;
    switch (row.m_status.m_state) {
    case SageMallSalesState::Unlinked:
        return SAGE_UI_SALES_UNLINKED_DETAIL_FORMAT.arg(QDir::toNativeSeparators(m_settingsFilePath),
                                                        mallSectionName(mall));
    case SageMallSalesState::NotProvided:
        return (metric() == SageSalesMetric::Visitors ? SAGE_UI_SALES_NOT_PROVIDED_VISITORS_FORMAT
                                                      : SAGE_UI_SALES_NOT_PROVIDED_RATE_FORMAT)
            .arg(SageSalesFormatter::mallShortName(mall));
    case SageMallSalesState::Error:
    case SageMallSalesState::Normal:
    case SageMallSalesState::Loading:
    case SageMallSalesState::Refreshing:
    case SageMallSalesState::EmptyRange:
        break;
    }
    return QString();
}

QStringList SageMallSalesTableModel::messageDetailForms(const SageMallSalesBoardRow& row) const
{
    const SageMallSalesStatusDto& status = row.m_status;
    if (status.m_state != SageMallSalesState::Error) {
        return {messageDetail(row)};
    }
    if (status.m_errorKind == SageMallErrorKind::RocketGrowth) {
        return rocketGrowthErrorDetailForms(status);
    }
    return connectionErrorDetailForms(status);
}

QStringList SageMallSalesTableModel::connectionErrorDetailForms(const SageMallSalesStatusDto& status)
{
    if (!status.m_lastSuccess.has_value()) {
        return {SAGE_UI_SALES_RETRY_HINT};
    }
    const QString lastSuccess =
        SAGE_UI_SALES_LAST_SUCCESS_FORMAT.arg(SageSalesFormatter::shortDateTimeLabel(*status.m_lastSuccess));
    return {SAGE_UI_SALES_PAIR_FORMAT.arg(lastSuccess, SAGE_UI_SALES_RETRY_HINT), lastSuccess};
}

QStringList SageMallSalesTableModel::rocketGrowthErrorDetailForms(const SageMallSalesStatusDto& status)
{
    if (!status.m_lastSuccess.has_value()) {
        return {SAGE_UI_SALES_PAIR_FORMAT.arg(SAGE_UI_SALES_ROCKET_GROWTH_EXCLUDED, SAGE_UI_SALES_RETRY_HINT),
                SAGE_UI_SALES_ROCKET_GROWTH_EXCLUDED};
    }
    const QString excludedSinceLastSuccess = SAGE_UI_SALES_PAIR_FORMAT.arg(
        SAGE_UI_SALES_ROCKET_GROWTH_EXCLUDED,
        SAGE_UI_SALES_LAST_SUCCESS_FORMAT.arg(SageSalesFormatter::shortDateTimeLabel(*status.m_lastSuccess)));
    return {SAGE_UI_SALES_PAIR_FORMAT.arg(excludedSinceLastSuccess, SAGE_UI_SALES_RETRY_HINT), excludedSinceLastSuccess,
            SAGE_UI_SALES_ROCKET_GROWTH_EXCLUDED};
}

bool SageMallSalesTableModel::hasRefundUndeductedData() const
{
    if (!m_summary.has_value() || !m_summary->isRefundDeducted()) {
        return false;
    }
    const QList<SageMallSalesBoardRow>& rows = m_board.mallRows();
    return std::any_of(rows.cbegin(), rows.cend(), [](const SageMallSalesBoardRow& row) {
        return row.m_hasData && !row.m_status.m_canDeductAllRefunds;
    });
}

bool SageMallSalesTableModel::isMessageRow(const SageMallSalesBoardRow& row)
{
    const SageMallSalesState state = row.m_status.m_state;
    return state == SageMallSalesState::Error || state == SageMallSalesState::Unlinked ||
           state == SageMallSalesState::NotProvided;
}

Qt::Alignment SageMallSalesTableModel::columnAlignment(SageMallSalesColumn column)
{
    switch (column) {
    case SageMallSalesColumn::Mall:
        return Qt::AlignLeft;
    case SageMallSalesColumn::Value:
    case SageMallSalesColumn::Share:
    case SageMallSalesColumn::Previous:
    case SageMallSalesColumn::Delta:
        return Qt::AlignRight;
    case SageMallSalesColumn::Rank:
    case SageMallSalesColumn::State:
    case SageMallSalesColumn::Count:
        break;
    }
    return Qt::AlignHCenter;
}

SageSalesMetric SageMallSalesTableModel::metric() const
{
    return m_summary.has_value() ? m_summary->metric() : SageSalesMetric::Revenue;
}

SageResultTotalRole SageMallSalesTableModel::totalDeltaRole() const
{
    if (m_board.isRefreshing()) {
        return SageResultTotalRole::Muted;
    }
    const SageSalesDeltaDirection direction =
        SageSalesFormatter::summaryDeltaDirection(*m_summary, m_summary->totalChange());
    if (direction == SageSalesDeltaDirection::NotCompared) {
        return SageResultTotalRole::Muted;
    }
    return direction == SageSalesDeltaDirection::Down ? SageResultTotalRole::Decrease : SageResultTotalRole::Amount;
}
