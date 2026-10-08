#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesSummary.h"
#include "ui/widgets/SageTitledCard.h"

#include <QColor>
#include <QList>
#include <QRect>
#include <QSize>
#include <QString>

#include <optional>

class QPaintEvent;
class QPainter;
class QWidget;

struct SageMallCompareRow
{
    SageMall m_mall = SageMall::Naver;
    QString m_name{};
    QColor m_markerColor{};
    QString m_value{};
    QColor m_valueColor{};
    bool m_hasBar = false;
    double m_barRatio = SAGE_SALES_EMPTY_VALUE;
    QColor m_barColor{};
    QString m_status{};
};

class SageMallCompareCard : public SageTitledCard
{
    Q_OBJECT

public:
    explicit SageMallCompareCard(QWidget* parent = nullptr);

    const QList<SageMallCompareRow>& rows() const;
    QString periodText() const;
    bool hasReference() const;
    double referenceRatio() const;
    QString referenceText() const;
    bool isCompactLayout() const;
    bool hasReferenceLegend() const;
    QList<QRect> itemRects() const;
    int compactNameWidth() const;
    int compactValueWidth() const;
    bool hasCompactBars() const;
    void setPeriod(SageSalesPeriod period);
    void setPeriodRange(const SageSalesPeriodRange& range);
    void setData(const SageSalesSummary& summary, const QList<SageMallSalesStatusDto>& statuses);

    static int compactBarWidth(int rowWidth, int nameWidth, int valueWidth);
    static bool canShowCompactBars(int barWidth);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void updatePeriodText();
    void rebuildRows();
    void drawRow(QPainter& painter, const QRect& rowRect, const SageMallCompareRow& row) const;
    void drawCompactRow(QPainter& painter, const QRect& rowRect, const SageMallCompareRow& row) const;
    void drawBar(QPainter& painter, const QRect& barRect, const SageMallCompareRow& row) const;
    void drawReferenceLegend(QPainter& painter, const QRect& legendRect) const;
    static int normalRowHeight();

private:
    SageSalesPeriod m_period = SageSalesPeriod::RecentMonth;
    SageSalesPeriodRange m_range{};
    std::optional<SageSalesSummary> m_summary{};
    QList<SageMallSalesStatusDto> m_statuses{};
    bool m_isAdditive = true;
    SageSalesUnit m_unit = SageSalesUnit::Won;
    QList<SageMallCompareRow> m_rows{};
    bool m_hasReference = false;
    double m_referenceRatio = SAGE_SALES_EMPTY_VALUE;
    QString m_referenceText{};
};
