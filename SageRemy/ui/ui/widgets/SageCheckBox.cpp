#include "ui/widgets/SageCheckBox.h"

SageCheckBox::SageCheckBox(SageCheckBoxVariant variant, const QString& text, QWidget* parent)
    : QCheckBox(text, parent)
    , m_variant(variant)
{
}

SageCheckBox::SageCheckBoxVariant SageCheckBox::variant() const
{
    return m_variant;
}
