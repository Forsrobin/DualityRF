#pragma once

#include <QColor>
#include <QFont>

class QApplication;
class QWidget;

namespace duality::Theme {

// Shared ink, metal, signal and warning colors for QSS and custom painters.
inline const QColor base("#111117");
inline const QColor panel("#24242e");
inline const QColor edge("#494957");
inline const QColor paper("#f3f0fa");
inline const QColor muted("#b6b4c3");
inline const QColor accent("#c396ff");
inline const QColor selection("#37284e");
inline const QColor pressed("#593d78");
inline const QColor rx("#75dec4");
inline const QColor tx("#ff795e");
inline const QColor scope("#0b0c14");

inline QColor faded(QColor color, int alpha)
{
    color.setAlpha(alpha);
    return color;
}

QFont display(int px);
QFont mono(int px);
void apply(QApplication &app);
void setRole(QWidget *widget, const char *role);

QRgb spectrumColor(float t);

// Pick the physical panel once, before creating any widgets. All layout and
// painting stays in native pixels, including the FFT and waterfall samplers.
inline const bool kSpi = qEnvironmentVariable("DUALITYRF_DISPLAY") == QLatin1String("spi");
inline const int kDisplayWidth = kSpi ? 320 : 480;
inline const int kDisplayHeight = kSpi ? 480 : 800;
inline const int kDialogWidth = kSpi ? 300 : 448;
inline const int kDialogHeight = kSpi ? 440 : 736;

inline const int kBarHeight = kSpi ? 40 : 46;
inline const int kControlHeight = kSpi ? 30 : 38;

// UI density is independent of panel resolution. DSI controls use 75% of
// the full-width artwork scale (1.5 × 0.75), rounded to native pixels.
inline int px(int units) { return kSpi ? units : (9 * units + 4) / 8; }
inline int artPx(int units) { return (kDisplayWidth * units + 160) / 320; }

inline constexpr float kMinDb = -110.0f;
inline constexpr float kMaxDb = 0.0f;

inline float normalizeDb(float db)
{
    return (db - kMinDb) / (kMaxDb - kMinDb);
}

} // namespace duality::Theme
