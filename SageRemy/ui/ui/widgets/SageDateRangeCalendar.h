#pragma once

#include <QColor>
#include <QDate>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QWidget>

class QMouseEvent;
class QPainter;
class QPaintEvent;

class SageDateRangeCalendar : public QWidget
{
    Q_OBJECT

public:
    explicit SageDateRangeCalendar(QWidget* parent = nullptr);

    void setToday(const QDate& today);
    void setDraftRange(const QDate& firstDate, const QDate& lastDate);
    QDate draftFirstDate() const;
    QDate draftLastDate() const;
    QDate rightMonth() const;
    bool canShowPreviousMonth() const;
    bool canShowNextMonth() const;
    bool isDateBlocked(const QDate& date) const;
    QRect dateCellRect(const QDate& date) const;
    QRect previousMonthButtonRect() const;
    QRect nextMonthButtonRect() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void draftRangeChanged();
    void displayedMonthChanged();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    enum class SageCalendarMonth
    {
        Left,
        Right
    };

    QDate displayedMonth(SageCalendarMonth month) const;
    int monthWidth() const;
    int monthLeft(SageCalendarMonth month) const;
    int calendarHeight() const;
    void showMonth(const QDate& rightMonth);
    void pickDate(const QDate& date);
    QDate findDateAt(const QPoint& position) const;
    void paintMonth(QPainter& painter, SageCalendarMonth month) const;
    void paintDayCell(QPainter& painter, const QDate& date, const QRect& cellRect) const;
    static void paintChevron(QPainter& painter, const QRect& buttonRect, bool pointsLeft, const QColor& color);
    static int firstColumn(const QDate& month);
    static int weekCount(const QDate& month);

private:
    QDate m_today{};
    QDate m_rightMonth{};
    QDate m_firstDate{};
    QDate m_lastDate{};
};
