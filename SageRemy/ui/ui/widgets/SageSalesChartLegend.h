#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QColor>
#include <QList>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QWidget>

class QEvent;
class QPaintEvent;

struct SageSalesLegendItem
{
    SageMall m_mall = SageMall::Naver;
    QString m_name{};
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
    bool isCompact() const;
    void setCompact(bool isCompact);
    int fullWidth() const;
    QStringList texts() const;
    QString toolTipAt(const QPoint& position) const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    int legendWidth(bool isCompact) const;
    int itemIndexAt(const QPoint& position) const;
    QRect itemRect(int index) const;
    static QString itemText(const SageSalesLegendItem& item, bool isCompact);
    static int itemWidth(const QString& text);

private:
    QList<SageSalesLegendItem> m_items{};
    bool m_isCompact = false;
};
