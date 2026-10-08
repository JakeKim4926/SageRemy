#pragma once

#include <QDate>
#include <QWidget>

class QHBoxLayout;
class QHideEvent;
class QKeyEvent;
class QPaintEvent;
class SageButton;
class SageDateRangeCalendar;
class SageLabel;
class SageLineEdit;

class SageDateRangePopup : public QWidget
{
    Q_OBJECT

public:
    explicit SageDateRangePopup(QWidget* parent);

    void openRange(const QDate& firstDate, const QDate& lastDate, const QDate& today);
    QDate draftFirstDate() const;
    QDate draftLastDate() const;
    bool canConfirm() const;
    SageDateRangeCalendar& calendar();

signals:
    void draftRangeChanged();
    void rangeAccepted(const QDate& firstDate, const QDate& lastDate);
    void canceled();

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private slots:
    void onCalendarDraftRangeChanged();
    void onCalendarDisplayedMonthChanged();
    void onConfirmButtonClicked();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    void syncDraftRows();
    int dateFieldWidth() const;

private:
    SageDateRangeCalendar* m_calendar = nullptr;
    SageLabel* m_startLabel = nullptr;
    SageLineEdit* m_startEdit = nullptr;
    SageLabel* m_rangeMarkLabel = nullptr;
    SageLabel* m_endLabel = nullptr;
    SageLineEdit* m_endEdit = nullptr;
    SageLabel* m_hintLabel = nullptr;
    SageButton* m_cancelButton = nullptr;
    SageButton* m_confirmButton = nullptr;
    QHBoxLayout* m_calendarLayout = nullptr;
    QHBoxLayout* m_dateRowLayout = nullptr;
    QDate m_today{};
    bool m_isAccepted = false;
};
