#pragma once

#include <QString>

enum class SageColumnAlign
{
    Left,
    Right,
    Center
};

enum class SageResultTotalRole
{
    Label,
    Count,
    Amount,
    AmountHighlight,
    Decrease,
    Muted
};

struct SageResultTotalCell
{
    int m_column = 0;
    QString m_text{};
    SageResultTotalRole m_role = SageResultTotalRole::Label;
};
