#pragma once

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageSalesChartTooltip.h"

#include <QColor>
#include <QList>
#include <QPen>
#include <QPixmap>
#include <QPoint>
#include <QPointF>
#include <QPointer>
#include <QRect>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QWidget>
#include <QtGlobal>

class QEvent;
class QHideEvent;
class QMouseEvent;
class QMoveEvent;
class QPaintEvent;
class QPainter;
class QResizeEvent;

struct SageSalesTrendSeries
{
    SageMall m_mall = SageMall::Naver;
    bool m_isRefreshing = false;
    QList<double> m_values{};
};

struct SageSalesTrendYTick
{
    double m_value = SAGE_SALES_EMPTY_VALUE;
    QString m_label{};
    int m_y = SAGE_NO_MARGIN;
};

struct SageSalesTrendXTick
{
    int m_binIndex = SAGE_INDEX_NONE;
    QString m_label{};
    int m_x = SAGE_NO_MARGIN;
};

struct SageSalesTrendLabel
{
    SageMall m_mall = SageMall::Naver;
    QString m_text{};
    QColor m_textColor{};
    QColor m_lineColor{};
    QPointF m_end{};
    double m_center = SAGE_SALES_EMPTY_VALUE;
};

class SageSalesTrendChart : public QWidget
{
    Q_OBJECT

public:
    explicit SageSalesTrendChart(QWidget* parent = nullptr);

    int binCount() const;
    QRect plotRect() const;
    QList<SageSalesTrendYTick> yTicks() const;
    QList<SageSalesTrendXTick> xTicks() const;
    double binX(int binIndex) const;
    QList<QPointF> seriesPoints(SageMall mall) const;
    bool hasAllMarkers() const;
    QList<SageSalesTrendLabel> seriesLabels() const;
    QRectF labelRect(const SageSalesTrendLabel& label) const;
    bool isEmptyState() const;
    QString emptyTitle() const;
    QString emptyBody() const;
    bool hasEmptyProgress() const;
    int emptyProgressPercent() const;
    int hoverIndex() const;
    const SageSalesChartTooltip* findTooltip() const;
    qint64 gridLayerCacheKey() const;
    qint64 seriesLayerCacheKey() const;
    void setPeriodRange(const SageSalesPeriodRange& range);
    void setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses);

    bool eventFilter(QObject* watched, QEvent* event) override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void rebuildAxis();
    bool hasCurrentPaintCache() const;
    void rebuildPaintCache();
    QPixmap transparentLayer() const;
    void setHoverIndex(int hoverIndex);
    void syncTooltip();
    void watchAncestorMoves();
    QPoint tooltipTopLeft(int tooltipWidth) const;
    QList<SageSalesTooltipRow> tooltipRows() const;
    QString tooltipCaption() const;
    int plotLeft() const;
    int plotRight() const;
    int plotBottom() const;
    double valueY(double value) const;
    int hoverBinAt(double pointerX) const;
    QList<QPointF> pointsOf(const SageSalesTrendSeries& series) const;
    static QColor lineColor(const SageSalesTrendSeries& series);
    static QString seriesLabelText(const SageSalesTrendSeries& series);
    static int xTickInterval(int binCount);
    static QPen hoverOutlinePen();
    QRect guideRect(int hoverIndex) const;
    QRect hoverBandRect(int hoverIndex) const;
    void drawGrid(QPainter& painter) const;
    void drawGuide(QPainter& painter) const;
    void drawSeries(QPainter& painter) const;
    void drawHoverMarkers(QPainter& painter) const;
    void drawAxisLabels(QPainter& painter) const;
    void drawSeriesLabels(QPainter& painter) const;
    void drawEmptyState(QPainter& painter) const;

private:
    SageSalesMetric m_metric = SageSalesMetric::Revenue;
    SageSalesPeriodRange m_range{};
    QList<SageSalesTrendSeries> m_series{};
    QList<double> m_totalSeries{};
    QList<SageMallSalesStatusDto> m_noDataStatuses{};
    QList<double> m_yTickValues{};
    QStringList m_yTickLabels{};
    double m_axisTop = SAGE_SALES_EMPTY_VALUE;
    int m_loadingCount = SAGE_SALES_MALL_COUNT_NONE;
    int m_doneCount = SAGE_SALES_MALL_COUNT_NONE;
    int m_linkedCount = SAGE_SALES_MALL_COUNT_NONE;
    int m_hoverIndex = SAGE_INDEX_NONE;
    QPixmap m_gridLayer{};
    QPixmap m_seriesLayer{};
    QList<SageSalesTrendYTick> m_cachedYTicks{};
    QList<SageSalesTrendXTick> m_cachedXTicks{};
    QList<SageSalesTrendLabel> m_cachedSeriesLabels{};
    bool m_hasValidPaintCache = false;
    QPointer<SageSalesChartTooltip> m_tooltip{};
};
