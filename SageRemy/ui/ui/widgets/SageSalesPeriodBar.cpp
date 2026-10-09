#include "ui/widgets/SageSalesPeriodBar.h"

#include "core/dashboard/SageSalesFormatter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageDateRangePopup.h"
#include "ui/widgets/SageFilterPillBar.h"
#include "ui/widgets/SageHourRangePopup.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SagePeriodField.h"

#include <QEvent>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QPoint>
#include <QSizePolicy>
#include <QSpacerItem>
#include <QStringList>

SageSalesPeriodBar::SageSalesPeriodBar(QWidget* parent)
    : QWidget(parent)
{
    createWidgets();
    createLayout();
    connectSignals();
    applyRecentPeriod(SageSalesPeriod::RecentMonth);
}

void SageSalesPeriodBar::setFixedNow(const QDateTime& now)
{
    m_fixedNow = now;
    if (m_period == SageSalesPeriod::RecentWeek || m_period == SageSalesPeriod::RecentMonth) {
        m_range = SageSalesPeriodRange::fromRecentDays(m_range.dayCount(), now.date());
        syncField();
        syncCaption();
    }
}

SageSalesPeriod SageSalesPeriodBar::period() const
{
    return m_period;
}

SageSalesPeriodRange SageSalesPeriodBar::periodRange() const
{
    return m_range;
}

QString SageSalesPeriodBar::caption() const
{
    return m_captionText;
}

SageFilterPillBar& SageSalesPeriodBar::pillBar()
{
    return *m_pillBar;
}

SagePeriodField& SageSalesPeriodBar::periodField()
{
    return *m_periodField;
}

SageDateRangePopup& SageSalesPeriodBar::dateRangePopup()
{
    return *m_dateRangePopup;
}

SageHourRangePopup& SageSalesPeriodBar::hourRangePopup()
{
    return *m_hourRangePopup;
}

bool SageSalesPeriodBar::renewRangeToNow()
{
    if (m_period == SageSalesPeriod::Custom) {
        return false;
    }
    const QDateTime now = currentDateTime();
    const QDate previousLastDate = m_range.lastDate();
    const QTime currentTime(now.time().hour(), now.time().minute());
    if (m_period != SageSalesPeriod::Today) {
        m_range = SageSalesPeriodRange::fromRecentDays(m_range.dayCount(), now.date());
    } else if (m_range.firstDate() != now.date()) {
        m_range = SageSalesPeriodRange::fromToday(
            now.date(), QTime(SAGE_SALES_FIRST_HOUR, SAGE_SALES_HOUR_START_MINUTE), currentTime);
    } else if (m_range.isEndCurrentTime()) {
        m_range = SageSalesPeriodRange::fromToday(now.date(), m_range.startTime(), currentTime);
    }
    syncField();
    syncCaption();
    return m_range.lastDate() != previousLastDate;
}

bool SageSalesPeriodBar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_captionLabel && event->type() == QEvent::Resize) {
        elideCaption();
    }
    return QWidget::eventFilter(watched, event);
}

void SageSalesPeriodBar::onPillBarPillClicked(int index)
{
    const SageSalesPeriod period = SAGE_SALES_PERIODS.at(index);
    if (period == SageSalesPeriod::Custom) {
        openDateRangePopup();
        return;
    }
    if (period == m_period) {
        return;
    }
    if (period == SageSalesPeriod::Today) {
        const QTime now = currentDateTime().time();
        applyTodayPeriod(QTime(SAGE_SALES_FIRST_HOUR, SAGE_SALES_HOUR_START_MINUTE), QTime(now.hour(), now.minute()),
                         true);
        return;
    }
    applyRecentPeriod(period);
}

void SageSalesPeriodBar::onPeriodFieldClicked()
{
    if (m_period == SageSalesPeriod::Today) {
        openHourRangePopup();
        return;
    }
    if (m_period == SageSalesPeriod::Custom) {
        openDateRangePopup();
    }
}

void SageSalesPeriodBar::onDateRangePopupDraftRangeChanged()
{
    m_periodField->setText(
        SageSalesFormatter::customFieldText(m_dateRangePopup->draftFirstDate(), m_dateRangePopup->draftLastDate()));
}

void SageSalesPeriodBar::onDateRangePopupRangeAccepted(const QDate& firstDate, const QDate& lastDate)
{
    m_periodField->setPopupOpen(false);
    applyPeriod(SageSalesPeriod::Custom, SageSalesPeriodRange::fromCustomDays(firstDate, lastDate));
}

void SageSalesPeriodBar::onDateRangePopupCanceled()
{
    m_periodField->setPopupOpen(false);
    m_pillBar->setSelectedIndex(static_cast<int>(SAGE_SALES_PERIODS.indexOf(m_period)));
    syncField();
}

void SageSalesPeriodBar::onHourRangePopupRangeAccepted(const QTime& startTime, const QTime& endTime,
                                                       bool isEndCurrentTime)
{
    m_periodField->setPopupOpen(false);
    applyTodayPeriod(startTime, endTime, isEndCurrentTime);
}

void SageSalesPeriodBar::onHourRangePopupCanceled()
{
    m_periodField->setPopupOpen(false);
}

void SageSalesPeriodBar::createWidgets()
{
    m_pillBar = new SageFilterPillBar(this);
    m_pillBar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    QStringList labels;
    for (const SageSalesPeriod period : SAGE_SALES_PERIODS) {
        labels.append(SageSalesFormatter::periodLabel(period));
    }
    m_pillBar->setLabels(labels);
    m_periodField = new SagePeriodField(this);
    m_captionLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, QString(), this);
    m_captionLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_captionLabel->installEventFilter(this);
    m_dateRangePopup = new SageDateRangePopup(this);
    m_hourRangePopup = new SageHourRangePopup(this);
}

void SageSalesPeriodBar::createLayout()
{
    setFixedHeight(SAGE_EDIT_HEIGHT);
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    layout->setSpacing(SAGE_NO_MARGIN);
    layout->addWidget(m_pillBar);
    m_fieldGap = new QSpacerItem(SAGE_NO_MARGIN, SAGE_NO_MARGIN, QSizePolicy::Fixed, QSizePolicy::Minimum);
    layout->addItem(m_fieldGap);
    layout->addWidget(m_periodField);
    layout->addSpacing(SAGE_PERIOD_FIELD_GAP);
    layout->addWidget(m_captionLabel, SAGE_LAYOUT_STRETCH);
}

void SageSalesPeriodBar::connectSignals()
{
    connect(m_pillBar, &SageFilterPillBar::pillClicked, this, &SageSalesPeriodBar::onPillBarPillClicked);
    connect(m_periodField, &SagePeriodField::clicked, this, &SageSalesPeriodBar::onPeriodFieldClicked);
    connect(m_dateRangePopup, &SageDateRangePopup::draftRangeChanged, this,
            &SageSalesPeriodBar::onDateRangePopupDraftRangeChanged);
    connect(m_dateRangePopup, &SageDateRangePopup::rangeAccepted, this,
            &SageSalesPeriodBar::onDateRangePopupRangeAccepted);
    connect(m_dateRangePopup, &SageDateRangePopup::canceled, this, &SageSalesPeriodBar::onDateRangePopupCanceled);
    connect(m_hourRangePopup, &SageHourRangePopup::rangeAccepted, this,
            &SageSalesPeriodBar::onHourRangePopupRangeAccepted);
    connect(m_hourRangePopup, &SageHourRangePopup::canceled, this, &SageSalesPeriodBar::onHourRangePopupCanceled);
}

QDateTime SageSalesPeriodBar::currentDateTime() const
{
    return m_fixedNow.isValid() ? m_fixedNow : QDateTime::currentDateTime();
}

void SageSalesPeriodBar::applyPeriod(SageSalesPeriod period, const SageSalesPeriodRange& range)
{
    m_period = period;
    m_range = range;
    m_pillBar->setSelectedIndex(static_cast<int>(SAGE_SALES_PERIODS.indexOf(period)));
    syncField();
    syncCaption();
    emit periodChanged(period, range);
}

void SageSalesPeriodBar::applyRecentPeriod(SageSalesPeriod period)
{
    const int dayCount = period == SageSalesPeriod::RecentWeek ? SAGE_RECENT_WEEK_DAYS : SAGE_RECENT_MONTH_DAYS;
    applyPeriod(period, SageSalesPeriodRange::fromRecentDays(dayCount, currentDateTime().date()));
}

void SageSalesPeriodBar::applyTodayPeriod(const QTime& startTime, const QTime& endTime, bool isEndCurrentTime)
{
    const QDate today = currentDateTime().date();
    applyPeriod(SageSalesPeriod::Today, isEndCurrentTime
                                            ? SageSalesPeriodRange::fromToday(today, startTime, endTime)
                                            : SageSalesPeriodRange::fromTodayHours(today, startTime, endTime));
}

void SageSalesPeriodBar::openDateRangePopup()
{
    m_dateRangePopup->openRange(m_range.firstDate(), m_range.lastDate(), currentDateTime().date());
    setFieldShown(true);
    m_periodField->setText(SageSalesFormatter::customFieldText(m_range.firstDate(), m_range.lastDate()));
    showPopup(*m_dateRangePopup);
}

void SageSalesPeriodBar::openHourRangePopup()
{
    const QDateTime now = currentDateTime();
    const QTime currentTime(now.time().hour(), now.time().minute());
    const bool isEndCurrentTime = m_range.isEndCurrentTime();
    const QTime endTime = isEndCurrentTime ? currentTime : m_range.endTime();
    m_hourRangePopup->openRange(now, m_range.startTime(), endTime, isEndCurrentTime);
    showPopup(*m_hourRangePopup);
}

void SageSalesPeriodBar::showPopup(QWidget& popup)
{
    layout()->activate();
    const QPoint fieldBottomLeft =
        m_periodField->mapToGlobal(QPoint(SAGE_NO_MARGIN, m_periodField->height() + SAGE_POPUP_OFFSET));
    const QWidget* topWindow = window();
    const int windowRight = topWindow->mapToGlobal(QPoint(topWindow->width(), SAGE_NO_MARGIN)).x();
    int left = fieldBottomLeft.x();
    if (left + popup.width() > windowRight) {
        left = m_periodField->mapToGlobal(QPoint(m_periodField->width(), SAGE_NO_MARGIN)).x() - popup.width();
    }
    popup.move(left, fieldBottomLeft.y());
    m_periodField->setPopupOpen(true);
    popup.show();
    popup.setFocus();
}

void SageSalesPeriodBar::setFieldShown(bool isShown)
{
    m_fieldGap->changeSize(isShown ? SAGE_PERIOD_FIELD_GAP : SAGE_NO_MARGIN, SAGE_NO_MARGIN, QSizePolicy::Fixed,
                           QSizePolicy::Minimum);
    m_periodField->setVisible(isShown);
    layout()->invalidate();
}

void SageSalesPeriodBar::syncField()
{
    const bool hasField = m_period == SageSalesPeriod::Today || m_period == SageSalesPeriod::Custom;
    setFieldShown(hasField);
    if (hasField) {
        m_periodField->setText(SageSalesFormatter::periodFieldText(m_range));
    }
}

void SageSalesPeriodBar::syncCaption()
{
    m_captionText = SageSalesFormatter::periodCaption(m_period, m_range);
    elideCaption();
}

void SageSalesPeriodBar::elideCaption()
{
    m_captionLabel->ensurePolished();
    const QFontMetrics metrics(m_captionLabel->font());
    m_captionLabel->setText(metrics.elidedText(m_captionText, Qt::ElideRight, m_captionLabel->width()));
}
