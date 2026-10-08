#pragma once

#include <QColor>
#include <QHeaderView>
#include <QImage>
#include <QRect>

namespace SageTestTablePixels {

inline QRect headerSectionRect(const QHeaderView& header, int section)
{
    return QRect(header.sectionViewportPosition(section), 0, header.sectionSize(section), header.height() - 1);
}

inline QRect inkBounds(const QImage& image, const QRect& area, const QColor& background)
{
    QRect bounds;
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            if (image.pixelColor(x, y) != background) {
                bounds |= QRect(x, y, 1, 1);
            }
        }
    }
    return bounds;
}

inline bool isPaddingInk(int gap)
{
    return gap >= 5 && gap <= 8;
}

}
