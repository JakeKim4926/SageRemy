#pragma once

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

    void openRange(const QDateTime& now, const QTime& startTime, const QTime& endTime);
    QComboBox& startCombo();
    QComboBox& endCombo();

signals:
    void rangeAccepted(const QTime& startTime, const QTime& endTime);
    void canceled();

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private slots:
    void onConfirmButtonClicked();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    void fillStartCombo(const QTime& currentTime);
    void fillEndCombo(const QTime& currentTime);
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
    bool m_isAccepted = false;
};
