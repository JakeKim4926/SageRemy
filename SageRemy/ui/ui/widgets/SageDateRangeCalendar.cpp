#include "ui/widgets/SageDateRangeCalendar.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/style/SageFontCatalog.h"

#include <QBrush>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QPolygonF>
#include <QSizePolicy>
#include <QString>
#include <qdrawutil.h>

#include <algorithm>

SageDateRangeCalendar::SageDateRangeCalendar(QWidget* parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void SageDateRangeCalendar::setToday(const QDate& today)
{
    m_today = today;
    update();
}

void SageDateRangeCalendar::setDraftRange(const QDate& firstDate, const QDate& lastDate)
{
    m_firstDate = firstDate;
    m_lastDate = lastDate;
    showMonth(lastDate.isValid() ? lastDate : firstDate);
}

QDate SageDateRangeCalendar::draftFirstDate() const
{
    return m_firstDate;
}

QDate SageDateRangeCalendar::draftLastDate() const
{
    return m_lastDate;
}

QDate SageDateRangeCalendar::rightMonth() const
{
    return m_rightMonth;
}

bool SageDateRangeCalendar::canShowPreviousMonth() const
{
    return displayedMonth(SageCalendarMonth::Left) > SageSalesPeriodRange::customEarliestDate(m_today);
}

bool SageDateRangeCalendar::canShowNextMonth() const
{
    return m_rightMonth < QDate(m_today.year(), m_today.month(), SAGE_SALES_MONTH_FIRST_DAY);
}

bool SageDateRangeCalendar::isDateBlocked(const QDate& date) const
{
    if (date > m_today || date < SageSalesPeriodRange::customEarliestDate(m_today)) {
        return true;
    }
    if (!m_firstDate.isValid() || m_lastDate.isValid()) {
        return false;
    }
    return date > SageSalesPeriodRange::customLastDateLimit(m_firstDate) ||
           date < SageSalesPeriodRange::customFirstDateLimit(m_firstDate);
}

QRect SageDateRangeCalendar::dateCellRect(const QDate& date) const
{
    for (const SageCalendarMonth month : {SageCalendarMonth::Left, SageCalendarMonth::Right}) {
        const QDate monthStart = displayedMonth(month);
        if (date.year() != monthStart.year() || date.month() != monthStart.month()) {
            continue;
        }
        const int cellIndex = firstColumn(monthStart) + date.day() - SAGE_SALES_MONTH_FIRST_DAY;
        const int column = cellIndex % SAGE_SALES_DAYS_PER_WEEK;
        const int row = cellIndex / SAGE_SALES_DAYS_PER_WEEK;
        return {monthLeft(month) + column * SAGE_CAL_CELL_WIDTH,
                SAGE_CAL_HEADER_HEIGHT + SAGE_CAL_WEEKDAY_HEIGHT + row * SAGE_CAL_CELL_HEIGHT, SAGE_CAL_CELL_WIDTH,
                SAGE_CAL_CELL_HEIGHT};
    }
    return {};
}

QRect SageDateRangeCalendar::previousMonthButtonRect() const
{
    return {monthLeft(SageCalendarMonth::Left),
            (SAGE_CAL_HEADER_HEIGHT - SAGE_DLG_CAPTION_BTN_SIZE) / SAGE_CENTER_DIVISOR, SAGE_DLG_CAPTION_BTN_SIZE,
            SAGE_DLG_CAPTION_BTN_SIZE};
}

QRect SageDateRangeCalendar::nextMonthButtonRect() const
{
    return {monthLeft(SageCalendarMonth::Right) + monthWidth() - SAGE_DLG_CAPTION_BTN_SIZE,
            (SAGE_CAL_HEADER_HEIGHT - SAGE_DLG_CAPTION_BTN_SIZE) / SAGE_CENTER_DIVISOR, SAGE_DLG_CAPTION_BTN_SIZE,
            SAGE_DLG_CAPTION_BTN_SIZE};
}

QSize SageDateRangeCalendar::sizeHint() const
{
    const int monthGridWidth = SAGE_CAL_CELL_WIDTH * SAGE_SALES_DAYS_PER_WEEK;
    return {monthGridWidth + SAGE_CAL_MONTH_GAP + monthGridWidth, calendarHeight()};
}

QSize SageDateRangeCalendar::minimumSizeHint() const
{
    return {SAGE_NO_MARGIN, calendarHeight()};
}

void SageDateRangeCalendar::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.fillRect(rect(), SAGE_COLOR_PANEL);
    paintMonth(painter, SageCalendarMonth::Left);
    paintMonth(painter, SageCalendarMonth::Right);
    paintChevron(painter, previousMonthButtonRect(), true,
                 canShowPreviousMonth() ? SAGE_COLOR_TEXT_MUTED : SAGE_COLOR_BORDER);
    paintChevron(painter, nextMonthButtonRect(), false, canShowNextMonth() ? SAGE_COLOR_TEXT_MUTED : SAGE_COLOR_BORDER);
}

void SageDateRangeCalendar::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        return;
    }
    const QPoint position = event->position().toPoint();
    if (previousMonthButtonRect().contains(position)) {
        if (canShowPreviousMonth()) {
            showMonth(m_rightMonth.addMonths(-SAGE_SALES_ONE_MONTH));
        }
        return;
    }
    if (nextMonthButtonRect().contains(position)) {
        if (canShowNextMonth()) {
            showMonth(m_rightMonth.addMonths(SAGE_SALES_ONE_MONTH));
        }
        return;
    }
    const QDate date = findDateAt(position);
    if (date.isValid() && !isDateBlocked(date)) {
        pickDate(date);
    }
}

QDate SageDateRangeCalendar::displayedMonth(SageCalendarMonth month) const
{
    return month == SageCalendarMonth::Right ? m_rightMonth : m_rightMonth.addMonths(-SAGE_SALES_ONE_MONTH);
}

int SageDateRangeCalendar::monthWidth() const
{
    return (width() - SAGE_CAL_MONTH_GAP) / SAGE_CENTER_DIVISOR;
}

int SageDateRangeCalendar::monthLeft(SageCalendarMonth month) const
{
    return month == SageCalendarMonth::Right ? monthWidth() + SAGE_CAL_MONTH_GAP : SAGE_NO_MARGIN;
}

int SageDateRangeCalendar::calendarHeight() const
{
    const int rows = std::max(weekCount(displayedMonth(SageCalendarMonth::Left)),
                              weekCount(displayedMonth(SageCalendarMonth::Right)));
    return SAGE_CAL_HEADER_HEIGHT + SAGE_CAL_WEEKDAY_HEIGHT + rows * SAGE_CAL_CELL_HEIGHT;
}

void SageDateRangeCalendar::showMonth(const QDate& rightMonth)
{
    const QDate monthStart(rightMonth.year(), rightMonth.month(), SAGE_SALES_MONTH_FIRST_DAY);
    const QDate earliestRightMonth = SageSalesPeriodRange::customEarliestDate(m_today).addMonths(SAGE_SALES_ONE_MONTH);
    m_rightMonth = std::max(monthStart, earliestRightMonth);
    updateGeometry();
    update();
    emit displayedMonthChanged();
}

void SageDateRangeCalendar::pickDate(const QDate& date)
{
    if (m_firstDate.isValid() && !m_lastDate.isValid()) {
        if (date < m_firstDate) {
            m_lastDate = m_firstDate;
            m_firstDate = date;
        } else {
            m_lastDate = date;
        }
    } else {
        m_firstDate = date;
        m_lastDate = QDate();
    }
    update();
    emit draftRangeChanged();
}

QDate SageDateRangeCalendar::findDateAt(const QPoint& position) const
{
    for (const SageCalendarMonth month : {SageCalendarMonth::Left, SageCalendarMonth::Right}) {
        const QDate monthStart = displayedMonth(month);
        for (int day = SAGE_SALES_MONTH_FIRST_DAY; day <= monthStart.daysInMonth(); ++day) {
            const QDate date(monthStart.year(), monthStart.month(), day);
            if (dateCellRect(date).contains(position)) {
                return date;
            }
        }
    }
    return {};
}

void SageDateRangeCalendar::paintMonth(QPainter& painter, SageCalendarMonth month) const
{
    const QDate monthStart = displayedMonth(month);
    const int left = monthLeft(month);
    const QRect titleRect(left + SAGE_DLG_CAPTION_BTN_SIZE, SAGE_NO_MARGIN,
                          monthWidth() - SAGE_DLG_CAPTION_BTN_SIZE * SAGE_CENTER_DIVISOR, SAGE_CAL_HEADER_HEIGHT);
    painter.setFont(SageFontCatalog::font(SageFontRole::Section));
    painter.setPen(SAGE_COLOR_TEXT);
    painter.drawText(titleRect, Qt::AlignCenter, SageSalesFormatter::calendarMonthTitle(monthStart));

    painter.setFont(SageFontCatalog::font(SageFontRole::Caption));
    painter.setPen(SAGE_COLOR_SECONDARY_TEXT);
    for (int column = SAGE_FIRST_INDEX; column < SAGE_UI_CALENDAR_WEEKDAYS.size(); ++column) {
        const QRect weekdayRect(left + column * SAGE_CAL_CELL_WIDTH, SAGE_CAL_HEADER_HEIGHT, SAGE_CAL_CELL_WIDTH,
                                SAGE_CAL_WEEKDAY_HEIGHT);
        painter.drawText(weekdayRect, Qt::AlignCenter, SAGE_UI_CALENDAR_WEEKDAYS.at(column));
    }

    for (int day = SAGE_SALES_MONTH_FIRST_DAY; day <= monthStart.daysInMonth(); ++day) {
        const QDate date(monthStart.year(), monthStart.month(), day);
        paintDayCell(painter, date, dateCellRect(date));
    }
}

void SageDateRangeCalendar::paintDayCell(QPainter& painter, const QDate& date, const QRect& cellRect) const
{
    const bool isEdge = date == m_firstDate || date == m_lastDate;
    const bool isBetween = m_lastDate.isValid() && date > m_firstDate && date < m_lastDate;
    if (isEdge) {
        painter.fillRect(cellRect, SAGE_COLOR_PRIMARY);
    } else if (isBetween) {
        painter.fillRect(cellRect, SAGE_COLOR_LIST_ROW_SELECTED);
    } else if (date == m_today) {
        const QBrush face(SAGE_COLOR_PANEL);
        qDrawPlainRect(&painter, cellRect, SAGE_COLOR_PRIMARY, SAGE_BORDER_THICKNESS, &face);
    }

    QColor textColor = SAGE_COLOR_TEXT;
    if (isDateBlocked(date)) {
        textColor = SAGE_COLOR_TEXT_PLACEHOLDER;
    } else if (isEdge) {
        textColor = SAGE_COLOR_BUTTON_TEXT;
    }
    painter.setFont(SageFontCatalog::font(isEdge ? SageFontRole::ListStrong : SageFontRole::List));
    painter.setPen(textColor);
    painter.drawText(cellRect, Qt::AlignCenter, QString::number(date.day()));
}

void SageDateRangeCalendar::paintChevron(QPainter& painter, const QRect& buttonRect, bool pointsLeft,
                                         const QColor& color)
{
    const QPointF origin(buttonRect.left() + (buttonRect.width() - SAGE_CAL_ARROW_WIDTH) / SAGE_CENTER_DIVISOR,
                         buttonRect.top() + (buttonRect.height() - SAGE_CAL_ARROW_HEIGHT) / SAGE_CENTER_DIVISOR);
    const double tipX = pointsLeft ? SAGE_CAL_ARROW_NEAR_X : SAGE_CAL_ARROW_FAR_X;
    const double tailX = pointsLeft ? SAGE_CAL_ARROW_FAR_X : SAGE_CAL_ARROW_NEAR_X;
    const QPolygonF chevron({
        origin + QPointF(tailX, SAGE_CAL_ARROW_TOP_Y),
        origin + QPointF(tipX, SAGE_CAL_ARROW_MIDDLE_Y),
        origin + QPointF(tailX, SAGE_CAL_ARROW_BOTTOM_Y),
    });
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(color, SAGE_ICON_STROKE));
    painter.setBrush(Qt::NoBrush);
    painter.drawPolyline(chevron);
    painter.restore();
}

int SageDateRangeCalendar::firstColumn(const QDate& month)
{
    return month.dayOfWeek() % SAGE_SALES_DAYS_PER_WEEK;
}

int SageDateRangeCalendar::weekCount(const QDate& month)
{
    const int cellCount = firstColumn(month) + month.daysInMonth();
    return (cellCount + SAGE_SALES_DAYS_PER_WEEK - SAGE_LAST_INDEX_OFFSET) / SAGE_SALES_DAYS_PER_WEEK;
}
