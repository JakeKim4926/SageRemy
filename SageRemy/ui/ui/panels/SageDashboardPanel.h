#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesPeriodRange.h"

#include <QWidget>

class SageButton;
class SageDashboardController;
class SageLabel;
class SageMallCompareCard;
class SageMallSalesTablePanel;
class SageSalesKpiStrip;
class SageSalesPeriodBar;
class SageSalesTrendCard;

class SageDashboardPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SageDashboardPanel(SageDashboardController& controller, QWidget* parent = nullptr);

public slots:
    void showErrorDetail(SageMall mall);

private slots:
    void onPeriodBarPeriodChanged(SageSalesPeriod period, const SageSalesPeriodRange& range);
    void onRefreshButtonClicked();
    void onControllerStateChanged();
    void onTablePanelOpenSettingsFolderRequested();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    void applyPeriod(SageSalesPeriod period, const SageSalesPeriodRange& range);

private:
    SageDashboardController& m_controller;
    SageSalesPeriodBar* m_periodBar = nullptr;
    SageLabel* m_syncLabel = nullptr;
    SageButton* m_refreshButton = nullptr;
    SageSalesKpiStrip* m_kpiStrip = nullptr;
    SageSalesTrendCard* m_trendCard = nullptr;
    SageMallCompareCard* m_compareCard = nullptr;
    SageMallSalesTablePanel* m_tablePanel = nullptr;
};
