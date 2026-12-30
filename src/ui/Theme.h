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
inline constexpr int kDisplayWidth = 320;
inline constexpr int kDisplayHeight = 480;
inline constexpr float kMinDb = -110.0f;
inline constexpr float kMaxDb = 0.0f;

inline float normalizeDb(float db)
{
    return (db - kMinDb) / (kMaxDb - kMinDb);
}

} // namespace duality::Theme
