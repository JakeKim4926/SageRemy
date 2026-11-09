#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QWidget>

class QFrame;
class SageLabel;
class SageSurface;

class SageHeaderPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SageHeaderPanel(QWidget* parent = nullptr);

public slots:
    void showMetric(SageSalesMetric metric);

private:
    void createWidgets();
    void createLayout();

private:
    SageSurface* m_surface = nullptr;
    QWidget* m_row = nullptr;
    SageLabel* m_titleLabel = nullptr;
    SageLabel* m_categoryLabel = nullptr;
    QFrame* m_bottomLine = nullptr;
};
