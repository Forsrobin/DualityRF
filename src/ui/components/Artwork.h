#pragma once

#include <QPixmap>

class QPainter;

namespace duality::Art {

enum class Glyph {
    Devices, UsbStick, RadioBoard, Fob, Capture, Remote, Looking, Sessions, Jam, Beacon, Settings,
    Repeater, Identifier, Debug, About, Power, Back, Clock
};

// Pixel-sized vector artwork shared by boot, launcher and program views.
QPixmap icon(Glyph glyph, int size, const QColor &color);
QPixmap appIcon();
QPixmap banner();
QPixmap landscape(bool portrait);
void wordmark(QPainter &p, const QRectF &bounds, const QColor &color);
void stripes(QPainter &p, const QRect &bounds, const QColor &color);

} // namespace duality::Art
