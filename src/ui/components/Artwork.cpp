#include "ui/components/Artwork.h"
#include "ui/Theme.h"

#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <cmath>

namespace duality::Art {

QPixmap icon(Glyph glyph, int size, const QColor &color)
{
    QPixmap result(size, size);
    result.fill(Qt::transparent);
    QPainter p(&result);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size / 32., size / 32.);
    p.setPen(QPen(color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    auto line = [&](QPolygonF points) { p.drawPolyline(points); };
    auto disk = [&](int x, int y, int r) {
        p.save();
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawEllipse(QPoint(x, y), r, r);
        p.restore();
    };
    auto waves = [&](int x, int y, int r, int start, int span) {
        p.drawArc(x - r, y - r, r * 2, r * 2, start * 16, span * 16);
    };
    switch (glyph) {
    case Glyph::Devices:
        p.drawRoundedRect(7, 9, 18, 19, 2, 2);
        p.drawLine(10, 9, 10, 2);
        p.drawLine(20, 6, 22, 6);
        p.fillRect(11, 13, 10, 5, color);
        for (int x : {12, 16, 20})
            p.drawLine(x, 22, x, 24);
        break;
    case Glyph::UsbStick:
        p.drawRoundedRect(9, 8, 14, 18, 2, 2);
        p.drawRect(12, 2, 8, 6);
        p.drawLine(13, 26, 13, 30);
        p.drawLine(19, 26, 19, 30);
        disk(16, 13, 1.5);
        p.drawLine(13, 21, 19, 21);
        break;
    case Glyph::RadioBoard:
        p.drawRoundedRect(3, 7, 26, 19, 2, 2);
        for (int x : {7, 16, 25})
            p.drawLine(x, 3, x, 7);
        p.drawRect(8, 12, 8, 8);
        p.drawLine(21, 13, 24, 13);
        p.drawLine(21, 18, 24, 18);
        p.drawLine(10, 26, 10, 29);
        p.drawLine(22, 26, 22, 29);
        break;
    case Glyph::Remote:
        p.drawRoundedRect(9, 9, 14, 21, 3, 3);
        for (int x : {13, 19})
            for (int y : {15, 20, 25})
                disk(x, y, 1.5);
        waves(16, 13, 11, 45, 90);
        waves(16, 13, 7, 45, 90);
        break;
    case Glyph::Fob:
        p.save();
        p.translate(13, 19);
        p.rotate(40);
        p.drawRoundedRect(-7, -11, 14, 22, 5, 5);
        p.drawLine(-3, -5, 3, -5);
        p.drawLine(-3, -1, 3, -1);
        disk(0, 6, 2);
        p.restore();
        waves(20, 10, 5, 8, 77);
        waves(20, 10, 9, 8, 77);
        break;
    case Glyph::Capture:
        for (int i = 0; i < 4; ++i) {
            line({{3, 10}, {3, 4}, {10, 4}});
            p.translate(32, 0);
            p.rotate(90);
        }
        disk(16, 16, 7);
        break;
    case Glyph::Looking:
        p.drawEllipse(QPoint(13, 13), 10, 10);
        line({{6, 14}, {10, 14}, {12, 9}, {15, 17}, {17, 13}, {20, 13}});
        p.setPen(QPen(color, 4, Qt::SolidLine, Qt::SquareCap));
        p.drawLine(21, 21, 28, 28);
        break;
    case Glyph::Sessions:
        line({{3, 25}, {3, 6}, {12, 6}, {15, 9}, {27, 9}, {27, 13}});
        p.drawPolygon(QPolygonF{{3, 26}, {6, 14}, {30, 14}, {27, 26}});
        p.drawLine(11, 19, 17, 19);
        break;
    case Glyph::Jam:
        for (int r : {9, 14}) {
            waves(16, 16, r, -36, 72);
            waves(16, 16, r, 144, 72);
        }
        p.setBrush(color);
        p.drawPolygon(QPolygonF{{19, 3}, {10, 17}, {16, 17}, {13, 29}, {22, 14}, {16, 14}});
        break;
    case Glyph::Beacon:
        disk(16, 11, 3);
        for (int r : {8, 13}) {
            waves(16, 11, r, -38, 76);
            waves(16, 11, r, 142, 76);
        }
        line({{10, 29}, {16, 12}, {22, 29}});
        p.drawLine(12, 25, 20, 25);
        break;
    case Glyph::Settings:
        p.drawEllipse(QPoint(16, 16), 10, 10);
        p.drawEllipse(QPoint(16, 16), 4, 4);
        p.setPen(QPen(color, 4, Qt::SolidLine, Qt::FlatCap));
        p.translate(16, 16);
        for (int i = 0; i < 8; ++i) {
            p.drawLine(0, -10, 0, -14);
            p.rotate(45);
        }
        break;
    case Glyph::Repeater:
        for (int i = 0; i < 2; ++i) {
            line({{4, 15}, {4, 12}, {7, 9}, {27, 9}});
            line({{22, 4}, {28, 9}, {22, 14}});
            p.translate(32, 32);
            p.rotate(180);
        }
        break;
    case Glyph::Identifier:
        for (int i = 0; i < 9; ++i) {
            const int h[] = {2, 5, 3, 9, 13, 5, 8, 4, 1};
            p.drawLine(4 + i * 3, 16 - h[i], 4 + i * 3, 16 + h[i]);
        }
        break;
    case Glyph::Debug:
        p.drawRoundedRect(8, 10, 16, 18, 7, 7);
        waves(16, 10, 5, 0, 180);
        p.drawLine(16, 16, 16, 27);
        for (int i = 0; i < 2; ++i) {
            line({{4, 9}, {4, 12}, {8, 15}});
            p.drawLine(3, 19, 8, 19);
            line({{8, 23}, {4, 26}, {4, 28}});
            p.translate(32, 0);
            p.scale(-1, 1);
        }
        break;
    case Glyph::About:
        p.drawEllipse(QPoint(16, 16), 13, 13);
        disk(16, 9, 2);
        line({{13, 15}, {16, 15}, {16, 23}});
        p.drawLine(13, 23, 19, 23);
        break;
    case Glyph::Power:
        p.setPen(QPen(color, 3.5, Qt::SolidLine, Qt::RoundCap));
        waves(16, 17, 12, 126, 288);
        p.drawLine(16, 3, 16, 15);
        break;
    case Glyph::Back:
        p.setPen(QPen(color, 3.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        line({{15, 6}, {5, 16}, {15, 26}});
        p.drawLine(5, 16, 27, 16);
        break;
    case Glyph::Clock:
        p.drawEllipse(QPoint(16, 16), 13, 13);
        line({{16, 8}, {16, 16}, {22, 19}});
        break;
    }
    return result;
}

void stripes(QPainter &p, const QRect &bounds, const QColor &color)
{
    p.save();
    p.setClipRect(bounds);
    p.setPen(QPen(color, 5));
    const int h = bounds.height();
    for (int x = bounds.left() - h; x < bounds.right() + 4; x += 13)
        p.drawLine(x, bounds.bottom(), x + h, bounds.top());
    p.restore();
}

void wordmark(QPainter &p, const QRectF &bounds, const QColor &color)
{
    // Cut a stencil bridge through the lettering. Scale the actual ink bounds
    // so the mark has the same footprint on different Qt font backends.
    QPainterPath text;
    auto font = Theme::display(64);
    font.setLetterSpacing(QFont::AbsoluteSpacing, -1.6);
    text.addText(0, 0, font, QStringLiteral("DUALITY RF"));
    const auto box = text.boundingRect();
    p.save();
    p.translate(bounds.topLeft());
    p.scale(bounds.width() / box.width(), bounds.height() / box.height());
    p.translate(-box.topLeft());
    QPainterPath cut;
    cut.addRect(box.left() - 1, box.center().y() - 1.5, box.width() + 2, 2);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillPath(text.subtracted(cut), color);
    p.restore();
}

namespace {
void mast(QPainter &p, int x, int ground, double scale, const QColor &ink)
{
    p.save();
    p.translate(x, ground);
    p.scale(scale, scale);
    // Lattice truss, aerials, service platforms and guy wires.
    p.setPen(QPen(ink, 0.8));
    for (int side : {-1, 1}) {
        p.drawLine(0, -56, side * 42, 0);
        p.drawLine(0, -40, side * 35, 0);
        for (int i = 0; i < 6; ++i)
            p.drawLine(side * (9 - i), -i * 9, -side * (8 - i), -(i + 1) * 9);
        p.setPen(QPen(ink, 1.9));
        p.drawLine(side * 10, 0, 0, -65);
        p.drawLine(side * 6, -46, side * 6, -56);
        p.setPen(QPen(ink, 0.8));
    }
    p.fillRect(-8, -31, 16, 3, ink);
    p.fillRect(-8, -47, 16, 3, ink);
    p.fillRect(-5, -57, 10, 2, ink);
    p.fillRect(-1, -70, 2, 21, ink);
    p.setBrush(ink);
    p.drawEllipse(QPointF(0, -69), 1.8, 1.8);
    p.restore();
}

void weather(QPixmap &pixmap)
{
    // Seeded grain belongs to the printed plate, never regenerated per frame.
    QRandomGenerator random(0xD4A1);
    QImage image = pixmap.toImage().convertToFormat(QImage::Format_RGB32);
    for (int y = 0; y < image.height(); ++y) {
        auto *row = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb c = row[x];
            const int n = random.bounded(32);
            int grain = n - 16;
            if (n == 0 && random.bounded(2) == 0)
                grain -= random.bounded(70);
            if (n == 31 && random.bounded(2) == 0)
                grain += random.bounded(60);
            if (qGray(c) < 40)
                grain /= 3;
            row[x] = qRgb(qBound(0, qRed(c) + grain, 255),
                          qBound(0, qGreen(c) + grain, 255),
                          qBound(0, qBlue(c) + grain, 255));
        }
    }
    pixmap = QPixmap::fromImage(image);
}
} // namespace

QPixmap appIcon()
{
    QPixmap icon(128, 128);
    icon.fill(Qt::transparent);
    QPainter p(&icon);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(Theme::accent);
    p.drawPolygon(QPolygon{{1, 1}, {108, 1}, {127, 20}, {127, 127}, {20, 127}, {1, 108}});
    p.setBrush(Theme::base);
    p.drawEllipse(QPoint(64, 34), 9, 9);
    p.setPen(QPen(Theme::base, 7, Qt::SolidLine, Qt::RoundCap));
    for (int r : {23, 39})
        for (int start : {-37, 143})
            p.drawArc(64 - r, 34 - r, 2 * r, 2 * r, start * 16, 74 * 16);
    p.drawLine(31, 110, 97, 110);
    p.drawLine(41, 109, 64, 36);
    p.drawLine(87, 109, 64, 36);
    p.drawLine(46, 90, 77, 74);
    p.drawLine(82, 90, 51, 74);
    return icon;
}

QPixmap landscape(bool portrait)
{
    const int h = portrait ? 300 : 82;
    const int ground = h - (portrait ? 38 : 8);
    const int height = portrait ? Theme::artPx(h) : Theme::px(h);
    // Widen the skyline for the shorter header without flattening the moon or mast.
    const int w = qRound(Theme::kDisplayWidth * double(h) / height);
    const int x = portrait ? 160 : w - 69;
    QPixmap image(Theme::kDisplayWidth, height);
    QPainter p(&image);
    p.setWindow(0, 0, w, h);
    QRandomGenerator rng(158);
    QLinearGradient sky(0, 0, 0, h);
    sky.setColorAt(0, QColor(portrait ? "#342158" : "#9254df"));
    sky.setColorAt(.38, QColor(portrait ? "#8342d3" : "#b57bff"));
    sky.setColorAt(.65, Theme::accent);
    sky.setColorAt(1, QColor("#f1ccff"));
    p.fillRect(p.window(), sky);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#f6e8ff"));
    const int radius = portrait ? 90 : 33;
    p.drawEllipse(QPoint(x + (portrait ? 0 : 6), ground - radius - 4), radius, radius);
    for (int i = 0; i < h; ++i)
        p.fillRect(rng.bounded(w), rng.bounded(h), rng.bounded(55), rng.bounded(1, 4),
                   QColor(63, 23, 118, rng.bounded(4, 34)));

    // Three layers of distant mountains, broken concrete and debris.
    const QColor inks[] = {QColor("#8449ba"), QColor("#43265f"), Theme::base};
    for (int layer = 0; layer < 3; ++layer) {
        const QColor ink = inks[layer];
        p.setPen(Qt::NoPen);
        p.setBrush(ink);
        QPolygonF ridge{{0., double(h)}};
        for (int i = 0; i <= w; i += 2) {
            const double level = portrait ? 1. : qBound(.17, (i - 120) / 88., 1.);
            const double peaks = 8 + 5 * std::sin(i / 19. + layer) + 2 * std::cos(i / 6.);
            const double y = ground + layer * 3 - level * (peaks * (2 - layer) *
                             (portrait ? 2 : .76) + rng.bounded(6));
            ridge << QPointF(i, y);
            if (layer && rng.bounded(10) == 0) {
                const int height = int(level * rng.bounded(4, portrait ? 32 : 14));
                p.fillRect(QRectF(i, y - height, rng.bounded(3, 12), height + 5), ink);
                p.fillRect(QRectF(i + 2, y - height - 4, 1, 6), ink);
            }
        }
        ridge << QPointF(w, h);
        p.drawPolygon(ridge);
        if (layer == 1) {
            mast(p, portrait ? 69 : 198 + (w - 320) / 2, ground, portrait ? 1.22 : .54, ink);
            mast(p, portrait ? 278 : w - 14, ground, portrait ? 1.0 : .68, ink);
        }
    }
    mast(p, x, ground + 4, portrait ? 2.9 : 1., Theme::base);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(Theme::base, portrait ? 2. : 1.));
    for (int side : {-1, 1}) {
        QPainterPath cable;
        const double start = ground - (portrait ? 128 : 43);
        cable.moveTo(x, start);
        cable.quadTo(x + side * 46, ground + 9, x + side * 100, ground - (portrait ? 74 : 32));
        p.drawPath(cable);
        if (portrait) {
            int pole = x + side * 100;
            p.fillRect(pole - 2, ground - 84, 5, 88, Theme::base);
            p.fillRect(pole - 11, ground - 76, 22, 4, Theme::base);
            cable.moveTo(pole, ground - 74);
            cable.quadTo(pole + side * 30, ground - 44, pole + side * 65, ground - 56);
            p.drawPath(cable);
        }
    }
    p.end();
    if (portrait)
        weather(image);
    return image;
}

QPixmap banner()
{
    auto image = landscape(false);
    QPainter p(&image);
    p.setWindow(0, 0, qRound(image.width() * 82. / image.height()), 82);
    wordmark(p, {12, 14, 171, 29}, Theme::base);
    p.setPen(Theme::base);
    QFont label = Theme::display(11);
    label.setLetterSpacing(QFont::AbsoluteSpacing, 1.8);
    p.setFont(label);
    p.drawText(13, 59, QStringLiteral("SDR TERMINAL"));
    stripes(p, {129, 51, 53, 8}, Theme::base);
    p.end();
    weather(image);
    return image;
}

} // namespace duality::Art
