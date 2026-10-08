#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesPeriodRange.h"

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QTime>
#include <QWidget>

class QEvent;
class QSpacerItem;
class SageDateRangePopup;
class SageFilterPillBar;
class SageHourRangePopup;
class SageLabel;
class SagePeriodField;

class SageSalesPeriodBar : public QWidget
{
    Q_OBJECT

public:
    explicit SageSalesPeriodBar(QWidget* parent = nullptr);

    void setFixedNow(const QDateTime& now);
    SageSalesPeriod period() const;
    SageSalesPeriodRange periodRange() const;
    QString caption() const;
    SageFilterPillBar& pillBar();
    SagePeriodField& periodField();
    SageDateRangePopup& dateRangePopup();
    SageHourRangePopup& hourRangePopup();
    bool renewRangeToNow();

    bool eventFilter(QObject* watched, QEvent* event) override;

signals:
    void periodChanged(SageSalesPeriod period, const SageSalesPeriodRange& range);

private slots:
    void onPillBarPillClicked(int index);
    void onPeriodFieldClicked();
    void onDateRangePopupDraftRangeChanged();
    void onDateRangePopupRangeAccepted(const QDate& firstDate, const QDate& lastDate);
    void onDateRangePopupCanceled();
    void onHourRangePopupRangeAccepted(const QTime& startTime, const QTime& endTime, bool isEndCurrentTime);
    void onHourRangePopupCanceled();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    QDateTime currentDateTime() const;
    void applyPeriod(SageSalesPeriod period, const SageSalesPeriodRange& range);
    void applyRecentPeriod(SageSalesPeriod period);
    void applyTodayPeriod(const QTime& startTime, const QTime& endTime, bool isEndCurrentTime);
    void openDateRangePopup();
    void openHourRangePopup();
    void showPopup(QWidget& popup);
    void setFieldShown(bool isShown);
    void syncField();
    void syncCaption();
    void elideCaption();

private:
    SageFilterPillBar* m_pillBar = nullptr;
    SagePeriodField* m_periodField = nullptr;
    SageLabel* m_captionLabel = nullptr;
    SageDateRangePopup* m_dateRangePopup = nullptr;
    SageHourRangePopup* m_hourRangePopup = nullptr;
    QSpacerItem* m_fieldGap = nullptr;
    QDateTime m_fixedNow{};
    SageSalesPeriod m_period = SageSalesPeriod::RecentMonth;
    SageSalesPeriodRange m_range{};
    QString m_captionText{};
};
