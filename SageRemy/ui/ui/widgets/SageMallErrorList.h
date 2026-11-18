#pragma once

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"

#include <QList>
#include <QRect>
#include <QSize>
#include <QWidget>

#include <optional>

class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;

class SageMallErrorList : public QWidget
{
    Q_OBJECT

public:
    explicit SageMallErrorList(QWidget* parent = nullptr);

    void setErrorStatuses(const QList<SageMallSalesStatusDto>& errorStatuses);
    std::optional<SageMall> currentMall() const;
    void setCurrentMall(SageMall mall);
    int itemCount() const;
    QRect itemRect(int itemIndex) const;

    QSize sizeHint() const override;

signals:
    void currentMallChanged(SageMall mall);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void paintItem(QPainter& painter, int itemIndex) const;
    void selectItem(int itemIndex);

private:
    QList<SageMallSalesStatusDto> m_errorStatuses{};
    int m_currentIndex = SAGE_INDEX_NONE;
};
