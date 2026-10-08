#include "ui/widgets/SageHourRangePopup.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageLabel.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QRect>
#include <QSignalBlocker>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QVBoxLayout>
#include <QVariant>
#include <qdrawutil.h>

#include <algorithm>

SageHourRangePopup::SageHourRangePopup(QWidget* parent)
    : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint)
{
    setAttribute(Qt::WA_NoMouseReplay);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumWidth(SAGE_TIME_POPUP_WIDTH);
    createWidgets();
    createLayout();
    connectSignals();
}

void SageHourRangePopup::openRange(const QDateTime& now, const QTime& startTime, const QTime& endTime,
                                   bool isEndCurrentTime)
{
    m_isAccepted = false;
    m_currentTime = QTime(now.time().hour(), now.time().minute());
    m_titleLabel->setText(SageSalesFormatter::todayPopupTitle(now.date()));
    {
        const QSignalBlocker startComboBlocker(m_startCombo);
        fillStartCombo();
        selectHourItem(*m_startCombo, startTime);
    }
    fillEndCombo(startTime);
    selectEndItem(endTime, isEndCurrentTime);
    syncComboWidths();
    adjustSize();
}

QComboBox& SageHourRangePopup::startCombo()
{
    return *m_startCombo;
}

QComboBox& SageHourRangePopup::endCombo()
{
    return *m_endCombo;
}

void SageHourRangePopup::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.fillRect(rect(), SAGE_COLOR_PANEL);
    painter.fillRect(QRect(SAGE_BORDER_THICKNESS, m_footerLayout->geometry().top() - SAGE_BORDER_THICKNESS,
                           width() - SAGE_BORDER_THICKNESS * SAGE_CENTER_DIVISOR, SAGE_BORDER_THICKNESS),
                     SAGE_COLOR_LIST_GRID);
    qDrawPlainRect(&painter, rect(), SAGE_COLOR_BUTTON_BORDER, SAGE_BORDER_THICKNESS);
}

void SageHourRangePopup::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
        return;
    }
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        onConfirmButtonClicked();
        return;
    }
    QWidget::keyPressEvent(event);
}

void SageHourRangePopup::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    if (!m_isAccepted) {
        emit canceled();
    }
}

void SageHourRangePopup::onStartComboCurrentIndexChanged()
{
    const QTime startTime = m_startCombo->currentData().toTime();
    QTime endTime = m_endCombo->currentData().toTime();
    bool isEndCurrentTime = isEndCurrentTimeSelected();
    if (endTime <= startTime) {
        const int nextHour = startTime.hour() + SAGE_SALES_ONE_HOUR;
        isEndCurrentTime =
            nextHour > SAGE_SALES_LAST_HOUR || QTime(nextHour, SAGE_SALES_HOUR_START_MINUTE) > m_currentTime;
        endTime = isEndCurrentTime ? m_currentTime : QTime(nextHour, SAGE_SALES_HOUR_START_MINUTE);
    }
    fillEndCombo(startTime);
    selectEndItem(endTime, isEndCurrentTime);
}

void SageHourRangePopup::onConfirmButtonClicked()
{
    m_isAccepted = true;
    const QTime startTime = m_startCombo->currentData().toTime();
    const QTime endTime = m_endCombo->currentData().toTime();
    const bool isEndCurrentTime = isEndCurrentTimeSelected();
    close();
    emit rangeAccepted(startTime, endTime, isEndCurrentTime);
}

void SageHourRangePopup::createWidgets()
{
    m_titleLabel = new SageLabel(SageLabel::SageLabelVariant::MutedCaption, QString(), this);
    m_startLabel = new SageLabel(SageLabel::SageLabelVariant::MutedCaption, SAGE_UI_PERIOD_START_LABEL, this);
    m_startLabel->setMinimumWidth(SAGE_POPUP_LABEL_WIDTH);
    m_startCombo = new QComboBox(this);
    m_startCombo->setMinimumWidth(SAGE_HOUR_COMBO_WIDTH);
    m_rangeMarkLabel = new SageLabel(SageLabel::SageLabelVariant::Hint, SAGE_UI_PERIOD_RANGE_MARK, this);
    m_rangeMarkLabel->setMinimumWidth(SAGE_TIME_POPUP_RANGE_MARK_WIDTH);
    m_rangeMarkLabel->setAlignment(Qt::AlignCenter);
    m_endLabel = new SageLabel(SageLabel::SageLabelVariant::MutedCaption, SAGE_UI_PERIOD_END_LABEL, this);
    m_endLabel->setMinimumWidth(SAGE_POPUP_LABEL_WIDTH);
    m_endCombo = new QComboBox(this);
    m_endCombo->setMinimumWidth(SAGE_HOUR_COMBO_WIDTH);
    m_hintLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, SAGE_UI_PERIOD_HOUR_HINT, this);
    m_cancelButton = new SageButton(SAGE_UI_PERIOD_CANCEL, this);
    m_cancelButton->setMinimumWidth(SAGE_LOGIN_DLG_BTN_WIDTH);
    m_confirmButton = new SageButton(SAGE_UI_PERIOD_CONFIRM, this);
    m_confirmButton->setVariant(SageButton::SageButtonVariant::Primary);
    m_confirmButton->setMinimumWidth(SAGE_LOGIN_DLG_BTN_WIDTH);
}

void SageHourRangePopup::createLayout()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS, SAGE_BORDER_THICKNESS,
                               SAGE_BORDER_THICKNESS);
    layout->setSpacing(SAGE_BORDER_THICKNESS);

    QVBoxLayout* contentLayout = new QVBoxLayout();
    layout->addLayout(contentLayout);
    contentLayout->setContentsMargins(SAGE_POPUP_PADDING, SAGE_POPUP_PADDING, SAGE_POPUP_PADDING, SAGE_POPUP_PADDING);
    contentLayout->setSpacing(SAGE_TIME_POPUP_ROW_GAP);
    contentLayout->addWidget(m_titleLabel);

    QHBoxLayout* rowLayout = new QHBoxLayout();
    contentLayout->addLayout(rowLayout);
    rowLayout->setSpacing(SAGE_POPUP_FIELD_GAP);
    rowLayout->addWidget(m_startLabel);
    rowLayout->addWidget(m_startCombo);
    rowLayout->addWidget(m_rangeMarkLabel);
    rowLayout->addWidget(m_endLabel);
    rowLayout->addWidget(m_endCombo);
    rowLayout->addStretch(SAGE_LAYOUT_STRETCH);
    contentLayout->addWidget(m_hintLabel);

    m_footerLayout = new QHBoxLayout();
    layout->addLayout(m_footerLayout);
    m_footerLayout->setContentsMargins(SAGE_POPUP_PADDING, SAGE_POPUP_PADDING, SAGE_POPUP_PADDING, SAGE_POPUP_PADDING);
    m_footerLayout->setSpacing(SAGE_POPUP_BUTTON_GAP);
    m_footerLayout->addStretch(SAGE_LAYOUT_STRETCH);
    m_footerLayout->addWidget(m_cancelButton);
    m_footerLayout->addWidget(m_confirmButton);
}

void SageHourRangePopup::connectSignals()
{
    connect(m_cancelButton, &SageButton::clicked, this, &SageHourRangePopup::close);
    connect(m_confirmButton, &SageButton::clicked, this, &SageHourRangePopup::onConfirmButtonClicked);
    connect(m_startCombo, &QComboBox::currentIndexChanged, this, &SageHourRangePopup::onStartComboCurrentIndexChanged);
}

void SageHourRangePopup::fillStartCombo()
{
    m_startCombo->clear();
    for (int hour = SAGE_SALES_FIRST_HOUR; hour <= SAGE_SALES_LAST_HOUR; ++hour) {
        const QTime time(hour, SAGE_SALES_HOUR_START_MINUTE);
        addHourItem(*m_startCombo, SageSalesFormatter::hourLabel(time), time, hour <= m_currentTime.hour());
    }
}

void SageHourRangePopup::fillEndCombo(const QTime& startTime)
{
    const QString currentLabel = SageSalesFormatter::currentTimeLabel(m_currentTime);
    m_endCombo->clear();
    m_currentEndIndex = SAGE_INDEX_NONE;
    if (m_currentTime.hour() == SAGE_SALES_FIRST_HOUR) {
        addHourItem(*m_endCombo, currentLabel, m_currentTime, true);
        m_currentEndIndex = m_endCombo->count() - SAGE_LAST_INDEX_OFFSET;
    }
    for (int hour = SAGE_SALES_FIRST_HOUR + SAGE_SALES_ONE_HOUR; hour <= SAGE_SALES_LAST_HOUR; ++hour) {
        const QTime time(hour, SAGE_SALES_HOUR_START_MINUTE);
        const bool isEnabled = hour <= m_currentTime.hour() && hour > startTime.hour();
        addHourItem(*m_endCombo, SageSalesFormatter::hourLabel(time), time, isEnabled);
        if (hour == m_currentTime.hour()) {
            addHourItem(*m_endCombo, currentLabel, m_currentTime, true);
            m_currentEndIndex = m_endCombo->count() - SAGE_LAST_INDEX_OFFSET;
        }
    }
}

void SageHourRangePopup::selectEndItem(const QTime& endTime, bool isEndCurrentTime)
{
    if (isEndCurrentTime) {
        m_endCombo->setCurrentIndex(m_currentEndIndex);
        return;
    }
    selectHourItem(*m_endCombo, endTime);
}

bool SageHourRangePopup::isEndCurrentTimeSelected() const
{
    return m_endCombo->currentIndex() == m_currentEndIndex;
}

void SageHourRangePopup::syncComboWidths()
{
    const int comboWidth =
        std::max({SAGE_HOUR_COMBO_WIDTH, m_startCombo->sizeHint().width(), m_endCombo->sizeHint().width()});
    m_startCombo->setMinimumWidth(comboWidth);
    m_endCombo->setMinimumWidth(comboWidth);
}

void SageHourRangePopup::addHourItem(QComboBox& combo, const QString& label, const QTime& time, bool isEnabled)
{
    combo.addItem(label, QVariant(time));
    if (isEnabled) {
        return;
    }
    QStandardItemModel* model = qobject_cast<QStandardItemModel*>(combo.model());
    if (model == nullptr) {
        return;
    }
    model->item(combo.count() - SAGE_LAST_INDEX_OFFSET)->setEnabled(false);
}

void SageHourRangePopup::selectHourItem(QComboBox& combo, const QTime& time)
{
    const int index = combo.findData(QVariant(time));
    if (index != SAGE_INDEX_NONE) {
        combo.setCurrentIndex(index);
    }
}
