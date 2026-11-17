#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesBasis.h"

#include <QWidget>

class QHideEvent;
class QKeyEvent;
class QPaintEvent;
class SageCheckBox;
class SageLabel;

class SageSalesBasisPopup : public QWidget
{
    Q_OBJECT

public:
    explicit SageSalesBasisPopup(QWidget* parent);

    void openBasis(SageSalesMetric metric, const SageSalesBasis& basis, bool isRefundUndeductedNoteVisible);
    SageCheckBox& refundCheck();
    SageCheckBox& shippingFeeCheck();
    SageLabel& shippingFeeNoteLabel();
    SageLabel& refundUndeductedNoteLabel();

signals:
    void basisChanged(const SageSalesBasis& basis);
    void closed();

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private slots:
    void onRefundCheckClicked(bool isChecked);
    void onShippingFeeCheckClicked(bool isChecked);

private:
    void createWidgets();
    void createLayout();
    void connectSignals();

private:
    SageCheckBox* m_refundCheck = nullptr;
    SageLabel* m_refundNoteLabel = nullptr;
    SageLabel* m_refundUndeductedNoteLabel = nullptr;
    SageCheckBox* m_shippingFeeCheck = nullptr;
    SageLabel* m_shippingFeeNoteLabel = nullptr;
    SageSalesBasis m_basis{};
};
