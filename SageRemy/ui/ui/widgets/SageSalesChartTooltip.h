#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QColor>
#include <QList>
#include <QSize>
#include <QString>
#include <QWidget>

class QPaintEvent;
class QPainter;
class QRect;

struct SageSalesTooltipRow
{
    SageMall m_mall = SageMall::Naver;
    QString m_name{};
    QString m_value{};
    QColor m_markerColor{};
    QColor m_nameColor{};
    QColor m_valueColor{};
    bool m_isValueStrong = true;
};

class SageSalesChartTooltip : public QWidget
{
    Q_OBJECT

public:
    explicit SageSalesChartTooltip(QWidget* parent = nullptr);

    QString title() const;
    QString caption() const;
    const QList<SageSalesTooltipRow>& rows() const;
    void setContent(const QString& title, const QString& caption, const QList<SageSalesTooltipRow>& rows);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int contentWidth() const;
    void drawTitleRow(QPainter& painter, const QRect& rowRect) const;
    static void drawMallRow(QPainter& painter, const QRect& rowRect, const SageSalesTooltipRow& row);

private:
    QString m_title{};
    QString m_caption{};
    QList<SageSalesTooltipRow> m_rows{};
};
