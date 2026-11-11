#pragma once

#include <QCheckBox>
#include <QString>

class SageCheckBox : public QCheckBox
{
    Q_OBJECT
    Q_PROPERTY(SageCheckBoxVariant variant READ variant CONSTANT)

public:
    enum class SageCheckBoxVariant
    {
        List,
        Popup
    };
    Q_ENUM(SageCheckBoxVariant)

    SageCheckBox(SageCheckBoxVariant variant, const QString& text, QWidget* parent = nullptr);

    SageCheckBoxVariant variant() const;

private:
    SageCheckBoxVariant m_variant = SageCheckBoxVariant::List;
};
