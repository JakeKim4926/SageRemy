#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QColor>
#include <QList>
#include <QSize>
#include <QString>
#include <QWidget>

class QPaintEvent;

struct SageSalesLegendItem
{
    SageMall m_mall = SageMall::Naver;
    QString m_text{};
    QColor m_lineColor{};
    QColor m_markerColor{};
    QColor m_textColor{};
};

class SageSalesChartLegend : public QWidget
{
    Q_OBJECT

public:
    explicit SageSalesChartLegend(QWidget* parent = nullptr);

    const QList<SageSalesLegendItem>& items() const;
    void setItems(const QList<SageSalesLegendItem>& items);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    static int itemWidth(const SageSalesLegendItem& item);

private:
    QList<SageSalesLegendItem> m_items{};
};
