#pragma once

#include "ui/style/SageBadgePainter.h"

#include <QSize>
#include <QString>
#include <QWidget>

class QPaintEvent;

class SageBadge : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(SageBadgeVariant variant READ variant WRITE setVariant NOTIFY variantChanged)

public:
    enum class SageBadgeVariant
    {
        Neutral,
        Loading,
        Error,
        Unlinked,
        NotProvided,
        EmptyRange
    };
    Q_ENUM(SageBadgeVariant)

    explicit SageBadge(SageBadgeVariant variant, QWidget* parent = nullptr);

    static SageBadgeColors variantColors(SageBadgeVariant variant);

    SageBadgeVariant variant() const;
    void setVariant(SageBadgeVariant variant);
    QString text() const;
    void setText(const QString& text);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void variantChanged();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    SageBadgeVariant m_variant;
    QString m_text;
};
