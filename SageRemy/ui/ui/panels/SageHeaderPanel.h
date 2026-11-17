#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBasis.h"

#include <QWidget>

class QFrame;
class SageLabel;
class SagePeriodField;
class SageSalesBasisPopup;
class SageSurface;

class SageHeaderPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SageHeaderPanel(QWidget* parent = nullptr);

    void setSalesBasis(const SageSalesBasis& basis);
    SagePeriodField& basisField();
    SageSalesBasisPopup& basisPopup();

signals:
    void salesBasisChanged(const SageSalesBasis& basis);

public slots:
    void showMetric(SageSalesMetric metric);
    void setRefundUndeductedNoteVisible(bool isVisible);

private slots:
    void onBasisFieldClicked();
    void onBasisPopupBasisChanged(const SageSalesBasis& basis);
    void onBasisPopupClosed();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    void syncBasisField();

private:
    SageSurface* m_surface = nullptr;
    QWidget* m_row = nullptr;
    SageLabel* m_titleLabel = nullptr;
    SageLabel* m_categoryLabel = nullptr;
    SagePeriodField* m_basisField = nullptr;
    SageSalesBasisPopup* m_basisPopup = nullptr;
    QFrame* m_bottomLine = nullptr;
    SageSalesMetric m_metric = SageSalesMetric::Revenue;
    SageSalesBasis m_basis{};
    bool m_isRefundUndeductedNoteVisible = false;
};
