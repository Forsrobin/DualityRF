#include "ui/Theme.h"

#include <QApplication>
#include <QFontDatabase>
#include <QStyle>
#include <QWidget>

#include <algorithm>
#include <array>

namespace duality::Theme {

QFont display(int px)
{
    QFont font(QStringLiteral("Noto Sans"));
    font.setPixelSize(px);
    font.setWeight(QFont::ExtraBold);
    font.setStretch(88);
    return font;
}

QFont mono(int px)
{
    QFont font(QStringLiteral("Noto Sans Mono"));
    font.setPixelSize(px);
    return font;
}

void setRole(QWidget *widget, const char *role)
{
    if (widget->property("role").toString() == QLatin1String(role))
        return;
    widget->setProperty("role", QString::fromLatin1(role));
    if (widget->testAttribute(Qt::WA_WState_Polished)) {
        widget->style()->unpolish(widget);
        widget->style()->polish(widget);
        widget->update();
    }
}

void apply(QApplication &app)
{
    // Match the touch layout on both the Pi and the development desktop.
    app.setStyle(QStringLiteral("Fusion"));
    for (const auto *name : {"NotoSans-Medium", "NotoSans-ExtraBold", "NotoSansMono-Regular"})
        QFontDatabase::addApplicationFont(QStringLiteral(":/fonts/%1.ttf").arg(QLatin1String(name)));

    QFont font(QStringLiteral("Noto Sans"));
    font.setPixelSize(kSpi ? 12 : 13);
    font.setWeight(QFont::Medium);
    app.setFont(font);
    QPalette palette;
    palette.setColor(QPalette::Window, base);
    palette.setColor(QPalette::Base, scope);
    palette.setColor(QPalette::AlternateBase, panel);
    palette.setColor(QPalette::Button, panel);
    palette.setColor(QPalette::Highlight, accent);
    palette.setColor(QPalette::HighlightedText, base);
    palette.setColor(QPalette::Link, rx);
    for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText}) {
        palette.setColor(role, paper);
        palette.setColor(QPalette::Disabled, role, muted);
    }
    app.setPalette(palette);

    QString sheet = QStringLiteral(R"(
QWidget { font-family: "Noto Sans"; font-weight: 500; font-size: 12px; selection-background-color: @accent; selection-color: @base; }
QLabel { background: transparent; color: @paper; }
QLabel[role="muted"] { color: @muted; }
#clockReadout { font-family: "Noto Sans Mono"; font-size: 13px; }
QLabel[role="title"] { color: @accent; font-size: 15px; font-weight: 800; }
QLabel[role="section"], QLabel[role="rx"], QLabel[role="tx"] {
    color: @accent; font-weight: 800; margin-top: 4px; padding: 3px 1px;
    border-bottom: 1px solid @edge;
}
QLabel[role="rx"] { color: @rx; }
QLabel[role="tx"] { color: @tx; }
QLabel[role="lamp"] { background: @tx; color: @base; font-weight: 800; padding: 2px 6px; }
QLabel[role="lamp"]:disabled { background: @panel; color: @muted; }
#programBar, #infoHeader { background: @panel; border-bottom: 2px solid @accent; }
#programTitle { font-weight: 800; font-size: 14px; }
#infoHeader QLabel { color: @accent; font-weight: 800; font-size: 15px; }
#programHelp, #touchDialog { border: 1px solid @accent; }
#touchDialog QLabel[role="section"] { font-size: 15px; padding-bottom: 7px; }
#touchDialog QPushButton { min-height: 24px; }
#touchFiles { background: @scope; border: 1px solid @edge; alternate-background-color: @panel; }
#touchFiles::item { min-height: 34px; padding-left: 5px; }
#touchFiles::item:selected { background: @selection; color: @accent; }
#helpBody { font-size: 13px; }
#repeaterStatus {
    color: @accent; background: @panel; font-family: "Noto Sans Mono"; padding: 3px;
}
QPushButton, QToolButton {
    background: #30303d; border: 1px solid #555563;
    border-top-color: #707080; color: @paper; padding: 5px 7px;
    min-height: 18px; font-weight: 800;
}
QToolButton { padding: 0px; }
QPushButton:checked, QPushButton[role="primary"], #backButton {
    color: @base; background: @accent; border-color: @accent;
}
QPushButton[role="danger"], #exitButton {
    color: @tx; border-color: #8f4850; background: #311d25;
}
QPushButton[role="stop"]:enabled { background: @tx; color: @base; border-color: @tx; }
QPushButton:pressed, QToolButton:pressed, QPushButton[role]:pressed,
#backButton:pressed, #exitButton:pressed { color: @base; background: @paper; border-color: @paper; }
QPushButton:disabled, QToolButton:disabled {
    color: #868693; background: #1d1d25; border: 1px solid #363642;
}
#deviceScanTitle { font-weight: 800; font-size: 15px; }
#deviceScanHint, #deviceNote { color: @muted; font-size: 11px; }
#deviceClear { font-size: 11px; padding: 3px 8px; }
#scanStart { font-size: 17px; padding: 12px; }
#panelTabBar, #vizSwitchRow { background: @panel; border-bottom: 1px solid @edge; }
#panelTabBar QPushButton, #vizSwitchRow QPushButton {
    padding: 5px 4px; background: @panel; color: @muted; border: 0px;
    border-bottom: 3px solid transparent; font-size: 11px;
}
#panelTabBar QPushButton:checked, #vizSwitchRow QPushButton:checked {
    background: @selection; border-bottom-color: @accent; color: @accent;
}
#panelTabBar QPushButton:disabled { color: #858592; background: #1d1d25; }
#panelTabBar QPushButton:pressed, #vizSwitchRow QPushButton:pressed { background: @pressed; color: @paper; }
QComboBox, QLineEdit, QAbstractSpinBox {
    background: @scope; color: @paper; border: 1px solid @edge;
    padding: 5px 7px; min-height: 18px;
}
QComboBox:focus, QLineEdit:focus, QAbstractSpinBox:focus { border-color: @accent; }
QComboBox:disabled, QLineEdit:disabled, QAbstractSpinBox:disabled {
    color: #888896; border-color: #33333e;
}
QComboBox { padding-right: 32px; }
QComboBox::drop-down {
    width: 28px; background: #2d2d39; border-left: 1px solid @edge;
}
QComboBox::down-arrow { image: url(:/assets/arrow-down-white.png); width: 10px; height: 7px; }
QComboBox QAbstractItemView { background: @panel; border: 1px solid @accent; }
QComboBox QAbstractItemView::item { min-height: 28px; }
QAbstractSpinBox { padding: 5px 5px; font-family: "Noto Sans Mono"; color: @accent; }
QAbstractSpinBox QLineEdit { color: @accent; font-family: "Noto Sans Mono"; padding: 0px; border: none; }
QAbstractSpinBox QLineEdit:disabled { color: @muted; }
QAbstractSpinBox::down-button, QAbstractSpinBox::up-button {
    subcontrol-origin: border; width: 28px; height: 28px;
    border: 1px solid @edge; background: #2d2d39;
}
QAbstractSpinBox::down-button { subcontrol-position: center left; }
QAbstractSpinBox::up-button { subcontrol-position: center right; }
QAbstractSpinBox::down-button:pressed, QAbstractSpinBox::up-button:pressed { background: @accent; }
QAbstractSpinBox::up-arrow { image: url(:/assets/arrow-up-white.png); width: 11px; height: 8px; }
QAbstractSpinBox::down-arrow { image: url(:/assets/arrow-down-white.png); width: 11px; height: 8px; }
QAbstractSpinBox::up-arrow:pressed { image: url(:/assets/arrow-up-black.png); }
QAbstractSpinBox::down-arrow:pressed { image: url(:/assets/arrow-down-black.png); }
QAbstractSpinBox::up-arrow:disabled { image: url(:/assets/arrow-up-gray.png); }
QAbstractSpinBox::down-arrow:disabled { image: url(:/assets/arrow-down-gray.png); }
QCheckBox { spacing: 8px; min-height: 25px; }
QCheckBox[role="warning"] { color: @tx; font-weight: 800; }
QCheckBox::indicator { width: 17px; height: 17px; border: 1px solid #6c6c7d; background: @scope; }
QCheckBox::indicator:checked { background: @accent; border: 4px solid @pressed; width: 11px; height: 11px; }
QGroupBox { border: none; }
QScrollArea { border: none; }
QScrollBar { background: @base; border: none; margin: 0px; }
QScrollBar:vertical { width: 14px; }
QScrollBar:horizontal { height: 14px; }
QScrollBar::handle { background: #707081; min-height: 32px; min-width: 32px; border: 3px solid @base; }
QScrollBar::handle:pressed { background: @accent; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
QTableWidget, QListWidget { background: @scope; border: 1px solid @edge; alternate-background-color: @panel; gridline-color: @edge; }
QListWidget::item { padding: 6px; }
QListWidget::item:selected { background: @selection; color: @accent; }
QHeaderView::section { background: @panel; color: @accent; padding: 3px; border: 0px; font-weight: 800; }
QProgressBar { background: @panel; border: none; }
QProgressBar::chunk { background: @accent; }
QStatusBar { border-top: 1px solid @edge; color: @paper; background: @panel; font-size: 11px; }
#toast { background: @panel; color: @paper; border: 1px solid @edge; border-left: 4px solid @accent; padding: 7px 10px; }
#NumpadOverlay { background: @base; border-top: 2px solid @accent; }
#NumpadHeader { background: @selection; }
#NumpadHeader QLabel { color: @muted; font-family: "Noto Sans Mono"; }
#NumpadHeader #newValue { color: @accent; }
#NumpadOverlay QPushButton { font-size: 16px; }
#NumpadOverlay #cancelKey { font-size: 12px; padding: 2px; }
#NumpadHeader #newValue[role="invalid"] { color: @tx; }
)");
    // Keep 38 px DSI controls including padding and borders. Only the
    // chrome scales down. Plots still sample the full native pixel grid.
    if (!kSpi) {
        sheet += QStringLiteral(R"(
QWidget { font-size: 13px; }
#clockReadout { font-size: 15px; }
QStatusBar { font-size: 12px; min-height: 24px; }
QLabel[role="title"], #infoHeader QLabel, #touchDialog QLabel[role="section"] { font-size: 17px; }
#programTitle { font-size: 15px; }
#deviceScanTitle { font-size: 19px; }
#deviceScanHint, #deviceNote { font-size: 13px; }
#deviceClear { font-size: 12px; padding: 6px 12px; }
#helpBody { font-size: 14px; }
QPushButton, QComboBox, QLineEdit, QAbstractSpinBox {
    padding: 6px 8px; min-height: 24px;
}
#touchDialog QPushButton { min-height: 26px; }
#touchFiles::item, QComboBox QAbstractItemView::item { min-height: 38px; }
#scanStart { font-size: 18px; padding: 8px; }
#panelTabBar QPushButton, #vizSwitchRow QPushButton {
    font-size: 12px; min-height: 27px; padding: 4px 5px;
}
QComboBox { padding-right: 40px; }
QComboBox::drop-down { width: 36px; }
QComboBox::down-arrow { width: 12px; height: 8px; }
QAbstractSpinBox { padding: 6px 5px; }
QAbstractSpinBox::down-button, QAbstractSpinBox::up-button { width: 36px; height: 36px; }
QAbstractSpinBox::down-arrow, QAbstractSpinBox::up-arrow { width: 12px; height: 9px; }
QCheckBox { min-height: 38px; spacing: 9px; }
QCheckBox::indicator { width: 20px; height: 20px; }
QCheckBox::indicator:checked { width: 14px; height: 14px; border-width: 4px; }
QScrollBar::handle { min-height: 38px; }
#NumpadOverlay QPushButton { font-size: 18px; }
#NumpadOverlay #cancelKey { font-size: 13px; }
#NumpadHeader QLabel { font-size: 14px; }
)");
    }
    sheet.replace(QStringLiteral("@base"), base.name());
    sheet.replace(QStringLiteral("@panel"), panel.name());
    sheet.replace(QStringLiteral("@edge"), edge.name());
    sheet.replace(QStringLiteral("@paper"), paper.name());
    sheet.replace(QStringLiteral("@muted"), muted.name());
    sheet.replace(QStringLiteral("@accent"), accent.name());
    sheet.replace(QStringLiteral("@selection"), selection.name());
    sheet.replace(QStringLiteral("@pressed"), pressed.name());
    sheet.replace(QStringLiteral("@rx"), rx.name());
    sheet.replace(QStringLiteral("@tx"), tx.name());
    sheet.replace(QStringLiteral("@scope"), scope.name());
    app.setStyleSheet(sheet);
}

QRgb spectrumColor(float t)
{
    // Compute the ramp once, never interpolate colors inside a live scanline.
    static const auto ramp = [] {
        const QColor stops[] = {scope, QColor("#232846"), QColor("#33577a"),
                                QColor("#48a9a0"), accent, QColor("#fcf8ff")};
        std::array<QRgb, 256> colors;
        for (int i = 0; i < 256; ++i) {
            const int j = std::min(i / 51, 4);
            const float u = (i - 51 * j) / 51.f;
            const auto mix = [u](int a, int b) { return qRound(a + (b - a) * u); };
            const QColor &a = stops[j], &b = stops[j + 1];
            colors[i] = qRgb(mix(a.red(), b.red()), mix(a.green(), b.green()),
                             mix(a.blue(), b.blue()));
        }
        return colors;
    }();
    return t > 0 ? ramp[qRound(std::min(t, 1.f) * 255)] : ramp.front();
}

} // namespace duality::Theme
