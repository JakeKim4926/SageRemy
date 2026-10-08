#pragma once

#include <QSize>
#include <QString>
#include <QWidget>

class QMouseEvent;
class QPaintEvent;

class SagePeriodField : public QWidget
{
    Q_OBJECT

public:
    explicit SagePeriodField(QWidget* parent = nullptr);

    QString text() const;
    void setText(const QString& text);
    bool isPopupOpen() const;
    void setPopupOpen(bool isPopupOpen);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    QString m_text{};
    bool m_isPopupOpen = false;
};
