#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesBoard.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/models/SageResultTotalCell.h"

#include <QAbstractTableModel>
#include <QList>
#include <QModelIndex>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <optional>

enum class SageMallSalesColumn
{
    Rank,
    Mall,
    Value,
    Share,
    Previous,
    Delta,
    State,
    Count
};

enum class SageMallSalesRole
{
    Mall = Qt::UserRole,
    State,
    HasData,
    DeltaDirection,
    Detail,
    IsMessage,
    HasFolderAction,
    DetailForms,
    HasErrorDetailAction
};

class SageMallSalesTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit SageMallSalesTableModel(QObject* parent = nullptr);

    using QAbstractTableModel::setData;
    void setPeriodRange(const SageSalesPeriodRange& range);
    void setSettingsFilePath(const QString& filePath);
    void setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses);
    QString noteText() const;
    QList<SageResultTotalCell> totalCells() const;

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    QString displayText(const SageMallSalesBoardRow& row, SageMallSalesColumn column) const;
    static QString messageToolTip(const SageMallSalesBoardRow& row);
    static QString messageCause(const SageMallSalesBoardRow& row);
    QString messageDetail(const SageMallSalesBoardRow& row) const;
    QStringList messageDetailForms(const SageMallSalesBoardRow& row) const;
    static QStringList connectionErrorDetailForms(const SageMallSalesStatusDto& status);
    static QStringList rocketGrowthErrorDetailForms(const SageMallSalesStatusDto& status);
    QString baseNoteText(int dataMallCount) const;
    bool hasRefundUndeductedData() const;
    static bool isMessageRow(const SageMallSalesBoardRow& row);
    static Qt::Alignment columnAlignment(SageMallSalesColumn column);
    SageSalesMetric metric() const;
    SageResultTotalRole totalDeltaRole() const;

private:
    std::optional<SageSalesSummary> m_summary{};
    SageMallSalesBoard m_board{};
    QList<SageMallSalesBoardRow> m_rows{};
    SageSalesPeriodRange m_range{};
    QString m_settingsFilePath{};
};
