#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesBoard.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"

#include <QColor>
#include <QFont>
#include <QList>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <optional>

class QEvent;
class QFontMetrics;
class QHBoxLayout;
class QPaintEvent;
class QPainter;
class QVBoxLayout;
class SageBadge;

struct SageSalesKpiCell
{
    QString m_label{};
    QStringList m_labelForms{};
    QString m_tag{};
    bool m_hasMarker = false;
    SageMall m_mall = SageMall::Naver;
    QColor m_markerColor{};
    QString m_value{};
    QColor m_valueColor{};
    QString m_unit{};
    QString m_delta{};
    QColor m_deltaColor{};
    QString m_sub{};
    QString m_subToolTip{};
    bool m_hasBadge = false;
    SageMallSalesState m_badgeState = SageMallSalesState::Normal;
    QString m_badgeLabel{};
};

class SageSalesKpiStrip : public QWidget
{
    Q_OBJECT

public:
    explicit SageSalesKpiStrip(QWidget* parent = nullptr);

    const QList<SageSalesKpiCell>& cells() const;
    int valuePixelSize(int cellIndex) const;
    int labelWidth(int cellIndex) const;
    QString displayedLabel(int cellIndex) const;
    QString toolTipAt(const QPoint& position) const;
    void setPeriodRange(const SageSalesPeriodRange& range);
    void setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void createWidgets();
    void createLayout();
    void rebuildCells();
    void syncBadges();
    SageSalesKpiCell totalCell(const SageSalesSummary& summary, const SageMallSalesBoard& board) const;
    SageSalesKpiCell mallCell(const SageSalesSummary& summary, const SageMallSalesBoardRow& row) const;
    static QColor deltaColor(SageSalesMetric metric, double change);
    static int dividerWidth(int cellIndex);
    bool hasDrawnCell(int cellIndex) const;
    QRect contentRect(int cellIndex) const;
    static QRect valueRowRect(const QRect& content);
    static QRect deltaRowRect(const QRect& content);
    int subRowCellIndexAt(const QPoint& position) const;
    QFont valueFont(int cellIndex) const;
    void drawCell(QPainter& painter, int cellIndex) const;
    static int labelTextWidth(const SageSalesKpiCell& cell, const QFontMetrics& metrics, int rowWidth);
    static QString fittedLabel(const SageSalesKpiCell& cell, const QFontMetrics& metrics, int width);
    static void drawLabelRow(QPainter& painter, const QRect& row, const SageSalesKpiCell& cell);
    void drawValueRow(QPainter& painter, const QRect& row, int cellIndex) const;
    static void drawDeltaRow(QPainter& painter, const QRect& row, const SageSalesKpiCell& cell);

private:
    QHBoxLayout* m_layout = nullptr;
    QList<QVBoxLayout*> m_cellLayouts{};
    QList<SageBadge*> m_badges{};
    std::optional<SageSalesSummary> m_summary{};
    QList<SageMallSalesStatusDto> m_statuses{};
    SageSalesPeriodRange m_range{};
    QString m_previousLabel{};
    QList<SageSalesKpiCell> m_cells{};
};
