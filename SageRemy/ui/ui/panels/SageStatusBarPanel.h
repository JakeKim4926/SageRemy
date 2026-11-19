#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QWidget>

class SageButton;
class SageDashboardController;
class SageElidedLabel;

class SageStatusBarPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SageStatusBarPanel(SageDashboardController& controller, QWidget* parent = nullptr);

    SageElidedLabel& statusLabel();
    SageButton& errorDetailButton();

signals:
    void errorDetailRequested(SageMall mall);

private slots:
    void onControllerStateChanged();
    void onErrorDetailButtonClicked();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    void updateErrorDetailButton();

private:
    SageDashboardController& m_controller;
    SageElidedLabel* m_statusLabel = nullptr;
    SageButton* m_errorDetailButton = nullptr;
};
