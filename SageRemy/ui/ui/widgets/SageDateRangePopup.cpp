#include "ui/widgets/SageDateRangePopup.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageDateRangeCalendar.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageLineEdit.h"

#include <QBrush>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QRect>
#include <QVBoxLayout>
#include <qdrawutil.h>

#include <algorithm>

SageDateRangePopup::SageDateRangePopup(QWidget* parent)
    : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint)
{
    setAttribute(Qt::WA_NoMouseReplay);
    setFocusPolicy(Qt::StrongFocus);
    setFixedWidth(SAGE_DATE_POPUP_WIDTH);
    createWidgets();
    createLayout();
    connectSignals();
}

void SageDateRangePopup::openRange(const QDate& firstDate, const QDate& lastDate, const QDate& today)
{
    m_isAccepted = false;
    m_today = today;
    m_calendar->setToday(today);
    m_calendar->setDraftRange(firstDate, lastDate);
    syncDraftRows();
    adjustSize();
}

QDate SageDateRangePopup::draftFirstDate() const
{
    return m_calendar->draftFirstDate();
}

QDate SageDateRangePopup::draftLastDate() const
{
    return m_calendar->draftLastDate();
}

bool SageDateRangePopup::canConfirm() const
{
    return m_confirmButton->isEnabled();
}

SageDateRangeCalendar& SageDateRangePopup::calendar()
{
    return *m_calendar;
}

void SageDateRangePopup::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.fillRect(rect(), SAGE_COLOR_PANEL);
    const int innerLeft = SAGE_BORDER_THICKNESS;
    const int innerWidth = width() - SAGE_BORDER_THICKNESS * SAGE_CENTER_DIVISOR;
    for (const QHBoxLayout* sectionLayout : {m_calendarLayout, m_dateRowLayout}) {
        const QRect sectionRect = sectionLayout->geometry();
        painter.fillRect(
            QRect(innerLeft, sectionRect.bottom() + SAGE_RECT_EDGE_OFFSET, innerWidth, SAGE_BORDER_THICKNESS),
            SAGE_COLOR_LIST_GRID);
    }
    qDrawPlainRect(&painter, rect(), SAGE_COLOR_BUTTON_BORDER, SAGE_BORDER_THICKNESS);
}

void SageDateRangePopup::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (canConfirm()) {
            onConfirmButtonClicked();
        }
        return;
    }
    QWidget::keyPressEvent(event);
}

void SageDateRangePopup::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    if (!m_isAccepted) {
        emit canceled();
    }
}

void SageDateRangePopup::onCalendarDraftRangeChanged()
{
    syncDraftRows();
    emit draftRangeChanged();
}

void SageDateRangePopup::onCalendarDisplayedMonthChanged()
{
    adjustSize();
    update();
}

void SageDateRangePopup::onConfirmButtonClicked()
{
    if (!canConfirm()) {
        return;
    }
    m_isAccepted = true;
    const QDate firstDate = draftFirstDate();
    const QDate lastDate = draftLastDate();
    close();
    emit rangeAccepted(firstDate, lastDate);
}

void SageDateRangePopup::createWidgets()
{
    m_calendar = new SageDateRangeCalendar(this);
    m_startLabel = new SageLabel(SageLabel::SageLabelVariant::MutedCaption, SAGE_UI_PERIOD_START_LABEL, this);
    m_startLabel->setMinimumWidth(SAGE_POPUP_LABEL_WIDTH);
    m_startEdit = new SageLineEdit(this);
    m_startEdit->setReadOnly(true);
    m_startEdit->setFocusPolicy(Qt::NoFocus);
    m_rangeMarkLabel = new SageLabel(SageLabel::SageLabelVariant::Hint, SAGE_UI_PERIOD_RANGE_MARK, this);
    m_rangeMarkLabel->setMinimumWidth(SAGE_POPUP_RANGE_MARK_WIDTH);
    m_rangeMarkLabel->setAlignment(Qt::AlignCenter);
    m_endLabel = new SageLabel(SageLabel::SageLabelVariant::MutedCaption, SAGE_UI_PERIOD_END_LABEL, this);
    m_endLabel->setMinimumWidth(SAGE_POPUP_LABEL_WIDTH);
    m_endEdit = new SageLineEdit(this);
    m_endEdit->setReadOnly(true);
    m_endEdit->setFocusPolicy(Qt::NoFocus);
    m_endEdit->setPlaceholderText(SAGE_UI_PERIOD_END_PLACEHOLDER);
    const int fieldWidth = dateFieldWidth();
    for (SageLineEdit* dateEdit : {m_startEdit, m_endEdit}) {
        dateEdit->setMinimumWidth(SAGE_DATE_FIELD_WIDTH);
        dateEdit->setMaximumWidth(fieldWidth);
    }
    m_hintLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, QString(), this);
    m_cancelButton = new SageButton(SAGE_UI_PERIOD_CANCEL, this);
    m_cancelButton->setMinimumWidth(SAGE_LOGIN_DLG_BTN_WIDTH);
    m_confirmButton = new SageButton(SAGE_UI_PERIOD_CONFIRM, this);
    m_confirmButton->setVariant(SageButton::SageButtonVariant::Primary);
    m_confirmButton->setMinimumWidth(SAGE_LOGIN_DLG_BTN_WIDTH);
}

void SageDateRangePopup::createLayout()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS,
                               SAGE_BORDER_THICKNESS);
    layout->setSpacing(SAGE_NO_MARGIN);

    m_calendarLayout = new QHBoxLayout();
    layout->addLayout(m_calendarLayout);
    m_calendarLayout->setContentsMargins(SAGE_POPUP_PADDING, SAGE_POPUP_PADDING, SAGE_POPUP_PADDING,
                                         SAGE_POPUP_PADDING);
    m_calendarLayout->addWidget(m_calendar);
    layout->addSpacing(SAGE_BORDER_THICKNESS);

    m_dateRowLayout = new QHBoxLayout();
    layout->addLayout(m_dateRowLayout);
    m_dateRowLayout->setContentsMargins(SAGE_POPUP_PADDING, SAGE_POPUP_PADDING, SAGE_POPUP_PADDING, SAGE_POPUP_PADDING);
    m_dateRowLayout->setSpacing(SAGE_POPUP_FIELD_GAP);
    m_dateRowLayout->addWidget(m_startLabel);
    m_dateRowLayout->addWidget(m_startEdit);
    m_dateRowLayout->addWidget(m_rangeMarkLabel);
    m_dateRowLayout->addWidget(m_endLabel);
    m_dateRowLayout->addWidget(m_endEdit);
    m_dateRowLayout->addStretch(SAGE_LAYOUT_STRETCH);
    layout->addSpacing(SAGE_BORDER_THICKNESS);

    QHBoxLayout* footerLayout = new QHBoxLayout();
    layout->addLayout(footerLayout);
    footerLayout->setContentsMargins(SAGE_POPUP_PADDING, SAGE_POPUP_PADDING, SAGE_POPUP_PADDING, SAGE_POPUP_PADDING);
    footerLayout->setSpacing(SAGE_POPUP_BUTTON_GAP);
    footerLayout->addWidget(m_hintLabel, SAGE_LAYOUT_STRETCH);
    footerLayout->addWidget(m_cancelButton);
    footerLayout->addWidget(m_confirmButton);
}

void SageDateRangePopup::connectSignals()
{
    connect(m_calendar, &SageDateRangeCalendar::draftRangeChanged, this,
            &SageDateRangePopup::onCalendarDraftRangeChanged);
    connect(m_calendar, &SageDateRangeCalendar::displayedMonthChanged, this,
            &SageDateRangePopup::onCalendarDisplayedMonthChanged);
    connect(m_cancelButton, &SageButton::clicked, this, &SageDateRangePopup::close);
    connect(m_confirmButton, &SageButton::clicked, this, &SageDateRangePopup::onConfirmButtonClicked);
}

void SageDateRangePopup::syncDraftRows()
{
    const QDate firstDate = draftFirstDate();
    const QDate lastDate = draftLastDate();
    const bool hasLastDate = lastDate.isValid();
    m_startEdit->setText(SageSalesFormatter::formatPeriodDate(firstDate));
    m_endEdit->setText(hasLastDate ? SageSalesFormatter::formatPeriodDate(lastDate) : QString());
    m_endEdit->setVariant(hasLastDate ? SageLineEdit::SageLineEditVariant::Normal
                                      : SageLineEdit::SageLineEditVariant::Active);
    m_hintLabel->setText(SageSalesFormatter::customRangeHint(firstDate, lastDate, m_today));
    m_confirmButton->setEnabled(SageSalesPeriodRange::isCustomRangeAllowed(firstDate, lastDate, m_today));
}

int SageDateRangePopup::dateFieldWidth() const
{
    const QFontMetrics metrics(m_endEdit->font());
    const int textWidth =
        std::max(metrics.horizontalAdvance(SageSalesFormatter::formatPeriodDate(QDate::currentDate())),
                 metrics.horizontalAdvance(SAGE_UI_PERIOD_END_PLACEHOLDER));
    const int chromeWidth = (SAGE_EDIT_BORDER_WIDTH + SAGE_EDIT_TEXT_LEFT_PAD) * SAGE_CENTER_DIVISOR;
    return std::max(SAGE_DATE_FIELD_WIDTH, textWidth + chromeWidth);
}
