#pragma once

#include <QFrame>
#include <QRect>
#include <QString>

class QHBoxLayout;
class QVBoxLayout;
class QWidget;
class SageLabel;

class SageTitledCard : public QFrame
{
    Q_OBJECT

public:
    SageTitledCard(const QString& title, int titleNoteGap, QWidget* parent = nullptr);

    QString title() const;
    void setTitle(const QString& title);
    int titleSpareWidth() const;
    QString note() const;
    void setNote(const QString& note);
    void addTitleWidget(QWidget* widget);
    void addBodyWidget(QWidget* body);
    QRect bodyRect() const;

private:
    void createWidgets(const QString& title);
    void createLayout(int titleNoteGap);

private:
    SageLabel* m_titleLabel = nullptr;
    SageLabel* m_noteLabel = nullptr;
    QFrame* m_titleLine = nullptr;
    QHBoxLayout* m_titleLayout = nullptr;
    QVBoxLayout* m_layout = nullptr;
};
