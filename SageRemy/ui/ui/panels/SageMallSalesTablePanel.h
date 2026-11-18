#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"

#include <QList>
#include <QString>
#include <QWidget>

class SageMallSalesTableDelegate;
class SageMallSalesTableModel;
class SageTableTotalBar;
class SageTableView;
class SageTitledCard;

class SageMallSalesTablePanel : public QWidget
{
    Q_OBJECT

public:
    explicit SageMallSalesTablePanel(QWidget* parent = nullptr);

    void setPeriodRange(const SageSalesPeriodRange& range);
    void setSettingsFilePath(const QString& filePath);
    void setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses);

signals:
    void openSettingsFolderRequested();
    void errorDetailRequested(SageMall mall);

private slots:
    void onModelReset();
    void onTableViewColumnPositionsChanged();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    void applyMessageCells();
    void updateTotalBarCells();

private:
    SageTitledCard* m_card = nullptr;
    SageTableView* m_tableView = nullptr;
    SageTableTotalBar* m_totalBar = nullptr;
    SageMallSalesTableModel* m_model = nullptr;
    SageMallSalesTableDelegate* m_delegate = nullptr;
};
