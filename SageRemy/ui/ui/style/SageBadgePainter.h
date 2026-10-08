#pragma once

#include <QColor>
#include <QRect>
#include <QString>

class QPainter;

struct SageBadgeColors
{
    QColor m_face{};
    QColor m_border{};
    QColor m_text{};
};

class SageBadgePainter
{
public:
    static int badgeWidth(const QString& text, int padX);
    static void paint(QPainter& painter, const QRect& rect, const QString& text, const SageBadgeColors& colors,
                      double radius);
};
