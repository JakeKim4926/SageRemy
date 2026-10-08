#pragma once

#include "SageDefine.h"

#include <QDateTime>
#include <QString>
#include <QTime>
#include <QWidget>

class QComboBox;
class QHBoxLayout;
class QHideEvent;
class QKeyEvent;
class QPaintEvent;
class SageButton;
class SageLabel;

class SageHourRangePopup : public QWidget
{
    Q_OBJECT

public:
    explicit SageHourRangePopup(QWidget* parent);

    void openRange(const QDateTime& now, const QTime& startTime, const QTime& endTime, bool isEndCurrentTime);
    QComboBox& startCombo();
    QComboBox& endCombo();

signals:
    void rangeAccepted(const QTime& startTime, const QTime& endTime, bool isEndCurrentTime);
    void canceled();

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private slots:
    void onStartComboCurrentIndexChanged();
    void onConfirmButtonClicked();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    void fillStartCombo();
    void fillEndCombo(const QTime& startTime);
    void selectEndItem(const QTime& endTime, bool isEndCurrentTime);
    bool isEndCurrentTimeSelected() const;
    void syncComboWidths();
    static void addHourItem(QComboBox& combo, const QString& label, const QTime& time, bool isEnabled);
    static void selectHourItem(QComboBox& combo, const QTime& time);

private:
    SageLabel* m_titleLabel = nullptr;
    SageLabel* m_startLabel = nullptr;
    QComboBox* m_startCombo = nullptr;
    SageLabel* m_rangeMarkLabel = nullptr;
    SageLabel* m_endLabel = nullptr;
    QComboBox* m_endCombo = nullptr;
    SageLabel* m_hintLabel = nullptr;
    SageButton* m_cancelButton = nullptr;
    SageButton* m_confirmButton = nullptr;
    QHBoxLayout* m_footerLayout = nullptr;
    QTime m_currentTime{};
    int m_currentEndIndex = SAGE_INDEX_NONE;
    bool m_isAccepted = false;
};
