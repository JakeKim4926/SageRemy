#pragma once

#include "ui/widgets/SageLabel.h"

#include <QString>

class QResizeEvent;

class SageElidedLabel : public SageLabel
{
    Q_OBJECT

public:
    SageElidedLabel(SageLabelVariant variant, const QString& text, QWidget* parent = nullptr);

    QString fullText() const;

public slots:
    void setText(const QString& text);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void elideText();

private:
    QString m_fullText{};
};
